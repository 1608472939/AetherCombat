#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttributeComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FHealthDepleted);

UCLASS()
class AETHERCOMBAT_API UAttributeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAttributeComponent();
    bool ApplyDamage(float Amount);
    float GetCurrentHealth() const { return Health; }
    float GetAttackScale() const { return AttackScale; }
    bool IsDead() const { return Health <= 0.f; }
    FHealthDepleted OnDeath;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(ReplicatedUsing=OnRep_Health)
    float Health = 100.f;
    UPROPERTY(EditDefaultsOnly, meta=(ClampMin="0"))
    float Defense = 0.f;
    UPROPERTY(EditDefaultsOnly, meta=(ClampMin="0"))
    float AttackScale = 1.f;
    UFUNCTION()
    void OnRep_Health();
};
