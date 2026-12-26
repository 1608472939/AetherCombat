#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatRules.h"
#include "GameplayTagContainer.h"
#include "CombatComponent.generated.h"

UCLASS()
class AETHERCOMBAT_API UCombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCombatComponent();
    bool Execute(Aether::Action Kind);
    bool IsDodging(double Now) const { return State.Effects.Has(Aether::Effect::Immunity,Now); }
    FGameplayTagContainer ActiveTags(double Now) const;
    double Remaining(Aether::Action Skill, double Now) const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    int GetEnergy() const { return Energy; }
    virtual void BeginPlay() override;

private:
    UPROPERTY(Replicated)
    int32 Energy = 100;
    UPROPERTY(Replicated)
    double ReadyAt[4] = {};
    UPROPERTY(Replicated)
    double EffectEnds[3] = {};
    UPROPERTY(Replicated)
    double LockedUntil = 0;
    UPROPERTY(Replicated)
    uint8 ActiveAction = 0;
    void PublishState();
    FTimerHandle RegenTimer;
    Aether::Timeline State;
    void Regenerate();
    void Sweep(Aether::Action Kind, float Damage);
};
