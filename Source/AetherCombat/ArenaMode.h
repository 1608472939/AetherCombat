#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ArenaMode.generated.h"

UCLASS()
class AArenaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AArenaMode();
    virtual void InitGame(const FString& Map, const FString& Options, FString& Error) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(Transient)
    TObjectPtr<class UBehaviorTree> EnemyTree;
private:
    FTimerHandle RoundTimer;
    TArray<double> TickSamples;
    double SampleStart = 0;
    void BeforeTick(UWorld* World, ELevelTick Type, float Delta);
    void AfterTick(UWorld* World, ELevelTick Type, float Delta);
    void UpdateRound();
    int Wave = 0;
    double NextWave = 0;
};

UCLASS()
class AArenaStage : public AActor
{
    GENERATED_BODY()
public:
    AArenaStage();
    virtual void BeginPlay() override;
};

UCLASS()
class AArenaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
