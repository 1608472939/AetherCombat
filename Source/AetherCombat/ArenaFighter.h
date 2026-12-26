#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ArenaFighter.generated.h"

class UAttributeComponent;
class UCombatComponent;
class UStaticMeshComponent;

UCLASS()
class AArenaFighter : public ACharacter
{
    GENERATED_BODY()
public:
    AArenaFighter(const FObjectInitializer& Init = FObjectInitializer::Get());
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UAttributeComponent> Health;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCombatComponent> Combat;
    UPROPERTY(Replicated)
    bool bEnemy = false;
    UFUNCTION(NetMulticast, Unreliable)
    void ShowAction(uint8 Kind, int32 Combo);
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    void Die();
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Helmet;
    UPROPERTY()
    TArray<TObjectPtr<class UAnimSequence>> Clips;
    void LoadPresentation();
    void PlayClip(int32 Index, float Duration = 0);
    int32 ActiveClip = INDEX_NONE;
    double ClipEnd = 0;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Blade;
    double SwingEnd = 0, FlashEnd = 0, GlowEnd = 0;
    float Side = 1;
};

UCLASS()
class AArenaPlayer : public AArenaFighter
{
    GENERATED_BODY()
public:
    AArenaPlayer(const FObjectInitializer& Init);
    virtual void Tick(float DeltaSeconds) override;
    virtual void PawnClientRestart() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
private:
    FTimerHandle SmokeTimer;
    bool bExercise = false;
    bool bCapture = false;
    float Elapsed = 0;
    void Forward(float Axis);
    void Right(float Axis);
    void Turn(float Axis);
    void Pitch(float Axis);
    void Sprint();
    void Walk();
    void Strike();
    void Dodge();
    void Burst();
    void Focus();
    void Leap();
    UFUNCTION(Server, Reliable)
    void ServerAction(uint8 Kind);
};

UCLASS()
class AEnemyCharacter : public AArenaFighter
{
    GENERATED_BODY()
public:
    AEnemyCharacter();
};
