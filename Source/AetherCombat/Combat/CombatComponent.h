#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatRules.h"
#include "CombatComponent.generated.h"

UCLASS()
class AETHERCOMBAT_API UCombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCombatComponent();
    bool Execute(Aether::Action Kind);
    bool IsDodging(double Now) const { return State.ImmuneUntil > Now; }
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    int GetEnergy() const { return Energy; }
    virtual void BeginPlay() override;

private:
    UPROPERTY(Replicated)
    int32 Energy = 100;
    FTimerHandle RegenTimer;
    Aether::Timeline State;
    void Regenerate();
    void Sweep(const Aether::Ability& Skill, float Damage);
};
