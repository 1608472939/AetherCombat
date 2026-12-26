#include "ArenaFighter.h"
#include "AetherCombat.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AArenaFighter::AArenaFighter(const FObjectInitializer& Init) : Super(Init)
{
    bReplicates = true;
    bUseControllerRotationYaw = false;
    Health = CreateDefaultSubobject<UAttributeComponent>("Health");
    Combat = CreateDefaultSubobject<UCombatComponent>("Combat");
    GetCapsuleComponent()->InitCapsuleSize(36, 88);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    auto* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = 500;
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate.Yaw = 650;
    Movement->AirControl = 0.35f;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Orb(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part = [&](FName Name, UStaticMesh* MeshAsset, FVector Offset, FVector Scale)
    {
        auto* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Piece->SetupAttachment(GetCapsuleComponent());
        Piece->SetStaticMesh(MeshAsset);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetRelativeLocation(Offset);
        Piece->SetRelativeScale3D(Scale);
        return Piece;
    };
    Body = Part("Armor", Cube.Object, {0,0,-19}, {.42,.54,1.34});
    Helmet = Part("Helmet", Orb.Object, {0,0,62}, {.51,.51,.51});
    Blade = Part("Weapon", Cube.Object, {50,41,15}, {1.2,.08,.15});
    Blade->SetRelativeRotation(FRotator(38,0,0));
}

void AArenaFighter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AArenaFighter, bEnemy);
}

void AArenaFighter::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer && !FParse::Param(FCommandLine::Get(),TEXT("ArenaShapes")))
        LoadPresentation();
    Health->OnDeath.AddUObject(this, &AArenaFighter::Die);
    if (Health->IsDead()) Die();
}

namespace
{
enum EClip { Idle, Jog, Air, Punch1, Punch2, Punch3, Dash, Heavy, Flinch, Death };
}

void AArenaFighter::LoadPresentation()
{
    const FString Root = TEXT("/Game/Characters/Mannequins/");
    const FString Model = Root + (bEnemy ? TEXT("Meshes/SKM_Manny_Simple") : TEXT("Meshes/SKM_Quinn_Simple"));
    if (!FPackageName::DoesPackageExist(Model)) return;
    auto* Skin = LoadObject<USkeletalMesh>(nullptr, *Model);
    if (!Skin) return;
    const TCHAR* Paths[] = {
        TEXT("Unarmed/MM_Idle"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Fwd"), TEXT("Unarmed/Jump/MM_Fall_Loop"),
        TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Unarmed/Attack/MM_Attack_02"), TEXT("Unarmed/Attack/MM_Attack_03"),
        TEXT("Unarmed/Jump/MM_Dash"), TEXT("Unarmed/Attack/MM_ChargedAttack"),
        // The rifle hit reactions are additive. Use a short full-body compression instead.
        TEXT("Unarmed/Jump/MM_Land"), TEXT("Death/MM_Death_Front_01")
    };
    for (const TCHAR* Path : Paths)
    {
        const FString Name = Root + TEXT("Anims/") + Path;
        UAnimSequence* Sequence = FPackageName::DoesPackageExist(Name) ? LoadObject<UAnimSequence>(nullptr,*Name) : nullptr;
        if (!Sequence || Sequence->IsValidAdditive() || Sequence->GetSkeleton() != Skin->GetSkeleton())
        {
            UE_LOG(LogAetherCombat,Warning,TEXT("Missing or incompatible clip %s"),*Name);
            Clips.Reset();
            return;
        }
        Clips.Add(Sequence);
    }
    GetMesh()->SetSkeletalMesh(Skin);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetRelativeLocationAndRotation({0,0,-88},FRotator(0,-90,0));
    CacheInitialMeshOffset(GetMesh()->GetRelativeLocation(), GetMesh()->GetRelativeRotation());
    Body->SetVisibility(false);
    Helmet->SetVisibility(false);
    Blade->SetVisibility(false);
    PlayClip(Idle);
    UE_LOG(LogAetherCombat,Log,TEXT("Loaded %s with %d clips"),*Skin->GetName(),Clips.Num());
}

void AArenaFighter::PlayClip(int32 Index, float Duration)
{
    if (!Clips.IsValidIndex(Index) || (Duration == 0 && ActiveClip == Index)) return;
    ActiveClip = Index;
    ClipEnd = GetWorld()->GetTimeSeconds() + Duration;
    GetMesh()->PlayAnimation(Clips[Index],Duration == 0 && Index != Death);
    GetMesh()->SetPlayRate(Duration > 0 ? Clips[Index]->GetPlayLength() / Duration : 1.f);
}

void AArenaFighter::Die()
{
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    SetActorEnableCollision(false);
    Helmet->SetVisibility(false);
    PlayClip(Death);
    Body->SetRelativeScale3D({.65,.75,.22});
    Body->SetRelativeLocation({0,0,-76});
    Blade->SetVisibility(false);
    if (HasAuthority()) SetLifeSpan(2.f);
    UE_LOG(LogAetherCombat, Log, TEXT("%s died"), *GetName());
}

void AArenaFighter::ShowAction_Implementation(uint8 Kind, int32 Combo)
{
    if (Health->IsDead() || GetNetMode() == NM_DedicatedServer) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Kind == 0) PlayClip(Punch1 + FMath::Clamp(Combo-1,0,2),.48f);
    if (Kind == 1) PlayClip(Dash,.30f);
    if (Kind == 2) PlayClip(Heavy,.55f);
    if (Kind == 4 && Now >= ClipEnd) PlayClip(Flinch,.25f);
    if (Kind == 4) FlashEnd = Now + .18;
    else if (Kind == 3) GlowEnd = Now + 4;
    else if (Kind == 1) FlashEnd = Now + .3;
    else
    {
        SwingEnd = Now + .28;
        Side = Combo == 2 ? -1.f : 1.f;
    }
}

void AArenaFighter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (GetNetMode() == NM_DedicatedServer) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Health->IsDead()) return;
    if (!Clips.IsEmpty())
    {
        if (Now >= ClipEnd)
            PlayClip(GetCharacterMovement()->IsFalling() ? Air : GetVelocity().SizeSquared2D() > 100 ? Jog : Idle);
        return;
    }
    const float Roll = Now < FlashEnd ? 22.f : 0.f;
    Body->SetRelativeRotation(FRotator(0,0,Roll));
    if (SwingEnd > Now)
    {
        const float Yaw = Side * (90.f - 180.f * (SwingEnd - Now) / .28);
        const FRotator Arc(0,Yaw,0);
        Blade->SetRelativeLocationAndRotation(Arc.Vector() * 85 + FVector(0,0,15), Arc);
    }
    else
    {
        Blade->SetRelativeLocationAndRotation({50,41,15}, FRotator(38,0,0));
    }
    Blade->SetRelativeScale3D({1.2, .08, Now < GlowEnd ? .4 : .15});
}
