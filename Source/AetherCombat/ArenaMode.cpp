#include "ArenaMode.h"
#include "ArenaAI.h"
#include "Components/BoxComponent.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "ArenaFighter.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "AetherCombat.h"

AArenaStage::AArenaStage()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>("Origin");
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Base(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Block = [&](FName Name, FVector At, FVector Size)
    {
        auto* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Box->SetupAttachment(RootComponent);
        Box->SetStaticMesh(Cube.Object);
        Box->SetMaterial(0,Base.Object);
        Box->SetRelativeLocation(At);
        Box->SetRelativeScale3D(Size);
        Box->SetCollisionProfileName("BlockAll");
    };
    Block("Floor", {0,0,-50}, {36,36,1});
    Block("North", {1800,0,110}, {.5,36,2.2});
    Block("South", {-1800,0,110}, {.5,36,2.2});
    Block("East", {0,1800,110}, {36,.5,2.2});
    Block("West", {0,-1800,110}, {36,.5,2.2});
    Block("CoverA", {0,650,105}, {.25,3,2.1});
    Block("CoverB", {0,-650,105}, {.25,3,2.1});
    auto* Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>("Horizon");
    Fog->SetupAttachment(RootComponent);
    Fog->SetFogDensity(.032f);
    Fog->SetFogHeightFalloff(.16f);
    Fog->SetFogInscatteringColor(FLinearColor(.16f,.32f,.52f));
    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>("Key");
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-56,-45,0));
    Sun->SetIntensity(4.f);
    auto* Fill = CreateDefaultSubobject<UDirectionalLightComponent>("Fill");
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeRotation(FRotator(-20,135,0));
    Fill->SetCastShadows(false);
    Fill->SetLightColor(FLinearColor(.32f,.55f,1.f));
    Fill->SetIntensity(2.f);
}

void AArenaStage::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() == NM_DedicatedServer) return;
    TInlineComponentArray<UStaticMeshComponent*> Blocks(this);
    for (auto* Block : Blocks)
    {
        const bool Floor = Block->GetFName() == TEXT("Floor");
        const bool Cover = Block->GetName().StartsWith(TEXT("Cover"));
        const FLinearColor Tint = Floor ? FLinearColor(.16f,.22f,.31f) :
            Cover ? FLinearColor(.88f,.27f,.065f) : FLinearColor(.055f,.105f,.19f);
        if (auto* Material = Block->CreateDynamicMaterialInstance(0))
            Material->SetVectorParameterValue(TEXT("Color"),Tint);
    }
}

AArenaMode::AArenaMode()
{
    DefaultPawnClass = AArenaPlayer::StaticClass();
    HUDClass = AArenaHUD::StaticClass();
}

void AArenaMode::InitGame(const FString& Map, const FString& Options, FString& Error)
{
    Super::InitGame(Map,Options,Error);
    GetWorld()->SpawnActor<AArenaStage>();
    EnemyTree = AArenaAI::BuildTree(this);
    // The Entry map has no brush. Navigation uses the union of component bounds.
    auto* Bounds = GetWorld()->SpawnActor<ANavMeshBoundsVolume>();
    if (Bounds)
    {
        auto* Area = NewObject<UBoxComponent>(Bounds);
        Area->SetMobility(EComponentMobility::Static);
        Area->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Area->SetCanEverAffectNavigation(false);
        Area->SetBoxExtent({1900,1900,400});
        Area->SetupAttachment(Bounds->GetRootComponent());
        Area->RegisterComponent();
        if (auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
            Nav->OnNavigationBoundsUpdated(Bounds);
    }
    for (int i = 0; i < 4; ++i)
        GetWorld()->SpawnActor<APlayerStart>(FVector(-550,i*150-225,100),FRotator::ZeroRotator);
}

void AArenaMode::BeginPlay()
{
    Super::BeginPlay();
    GetWorldTimerManager().SetTimer(RoundTimer,this,&AArenaMode::UpdateRound,1.f,true);
    if (FParse::Param(FCommandLine::Get(),TEXT("ArenaProfile")))
    {
        TickSamples.Reserve(1200);
        FWorldDelegates::OnWorldTickStart.AddUObject(this,&AArenaMode::BeforeTick);
        FWorldDelegates::OnWorldTickEnd.AddUObject(this,&AArenaMode::AfterTick);
    }
}

void AArenaMode::BeforeTick(UWorld* World, ELevelTick Type, float Delta)
{
    if (World == GetWorld()) SampleStart = FPlatformTime::Seconds();
}

void AArenaMode::AfterTick(UWorld* World, ELevelTick Type, float Delta)
{
    if (World != GetWorld() || SampleStart == 0 || World->GetTimeSeconds() < 5 || TickSamples.Num() >= 1200) return;
    TickSamples.Add((FPlatformTime::Seconds()-SampleStart)*1000.);
    if (TickSamples.Num() == 1200)
    {
        int Alive = 0;
        for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
            if (!It->Health->IsDead()) ++Alive;
        TickSamples.Sort();
        UE_LOG(LogAetherCombat,Display,TEXT("WorldTick samples=1200 alive=%d median=%.4fms p95=%.4fms"),
            Alive,(TickSamples[599]+TickSamples[600])*.5,TickSamples[1139]);
    }
}

void AArenaMode::EndPlay(const EEndPlayReason::Type Reason)
{
    FWorldDelegates::OnWorldTickStart.RemoveAll(this);
    FWorldDelegates::OnWorldTickEnd.RemoveAll(this);
    Super::EndPlay(Reason);
}

void AArenaMode::UpdateRound()
{
    UWorld* World = GetWorld();
    for (auto It = World->GetPlayerControllerIterator(); It; ++It)
        if (It->IsValid() && !It->Get()->GetPawn()) RestartPlayer(It->Get());

    for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
        if (!It->Health->IsDead()) return;
    if (World->GetTimeSeconds() < NextWave) return;
    NextWave = World->GetTimeSeconds() + 5;
    ++Wave;
    int Count = FMath::Min(Wave + 1, 6);
    int Load = 0;
    if (FParse::Value(FCommandLine::Get(),TEXT("ArenaBots="),Load))
        Count = FMath::Clamp(Load,1,100);
    const bool RouteTest = FParse::Param(FCommandLine::Get(),TEXT("ArenaRoute"));
    if (RouteTest)
    {
        Count = 1;
        if (auto* PC = World->GetFirstPlayerController(); PC && PC->GetPawn())
            PC->GetPawn()->SetActorLocation({-320,650,96});
    }
    for (int i = 0; i < Count; ++i)
    {
        const FVector Spawn(220 + (i / 10)*135, (i%10 - (FMath::Min(Count,10)-1)*.5)*135, 96);
        World->SpawnActor<AEnemyCharacter>(RouteTest ? FVector(320,650,96) : Spawn,FRotator(0,180,0));
    }
    UE_LOG(LogAetherCombat, Display, TEXT("Wave %d requested %d enemies"),Wave,Count);
}

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<AArenaPlayer>(PlayerOwner->GetPawn());
    if (!Player || !Canvas) return;
    const float HP = Player->Health->GetCurrentHealth();
    const int Energy = Player->Combat->GetEnergy();
    DrawRect(FLinearColor(.012f,.022f,.045f,.9f),20,20,308,128);
    DrawText(FString::Printf(TEXT("AETHER   /   HP %.0f     ENERGY %d"),HP,Energy),
        FLinearColor::White,32,29,nullptr,1.15f);
    DrawRect(FLinearColor(.15f,.9f,.68f),32,58,2.8f*HP,10);
    DrawRect(FLinearColor(.3f,.55f,1),32,76,2.8f*Energy,8);
    if (const auto* State = GetWorld()->GetGameState())
    {
        const double Now = State->GetServerWorldTimeSeconds();
        const auto* Skills = Player->Combat.Get();
        DrawText(FString::Printf(TEXT("DODGE %.1f    BURST %.1f    FOCUS %.1f"),
            Skills->Remaining(Aether::Action::Dodge,Now), Skills->Remaining(Aether::Action::Burst,Now),
            Skills->Remaining(Aether::Action::Focus,Now)),FLinearColor::White,32,108);
        DrawText(Skills->ActiveTags(Now).ToStringSimple(), FLinearColor(.4f,.95f,1),32,128);
    }
    DrawRect(FLinearColor(.012f,.022f,.045f,.88f),16,Canvas->SizeY-52,399,34);
    DrawText(TEXT("LMB Strike    RMB Dodge    Q Burst    E Focus    Shift Sprint"),
        FLinearColor::White,28,Canvas->SizeY-42,nullptr,1.1f);
    if (HP <= 0) DrawText(TEXT("Reforming..."),FLinearColor::White,Canvas->SizeX*.45,150,nullptr,2);
    for (TActorIterator<AArenaFighter> It(GetWorld()); It; ++It)
    {
        if (*It == Player || It->Health->IsDead()) continue;
        FVector2D Point;
        if (!PlayerOwner->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,115),Point,true)) continue;
        DrawRect(FLinearColor::Black,Point.X-31,Point.Y,62,7);
        DrawRect(It->bEnemy ? FLinearColor(1,.16f,.05f) : FLinearColor::Green,
            Point.X-30,Point.Y+1,.6f*It->Health->GetCurrentHealth(),5);
    }
}
