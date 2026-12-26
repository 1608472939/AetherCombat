#include "ArenaFighter.h"
#include "AetherCombat.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AArenaFighter::AArenaFighter()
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
    Part("Helmet", Orb.Object, {0,0,62}, {.51,.51,.51});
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
    Health->OnDeath.AddUObject(this, &AArenaFighter::Die);
    if (Health->IsDead()) Die();
}

void AArenaFighter::Die()
{
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    SetActorEnableCollision(false);
    Body->SetRelativeScale3D({.65,.75,.22});
    Body->SetRelativeLocation({0,0,-76});
    Blade->SetVisibility(false);
    if (HasAuthority()) SetLifeSpan(2.f);
    UE_LOG(LogAetherCombat, Log, TEXT("%s died"), *GetName());
}

void AArenaFighter::ShowAction_Implementation(uint8 Kind, int32 Combo)
{
    const double Now = GetWorld()->GetTimeSeconds();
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
