#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "AetherCombat.h"

UAttributeComponent::UAttributeComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UAttributeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UAttributeComponent, Health);
}

void UAttributeComponent::OnRep_Health()
{
    UE_LOG(LogAetherCombat, Verbose, TEXT("Health %s = %.0f"), *GetOwner()->GetName(), Health);
    if (IsDead()) OnDeath.Broadcast();
}

bool UAttributeComponent::ApplyDamage(float Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || IsDead()) return false;
    const auto* Combat = GetOwner()->FindComponentByClass<UCombatComponent>();
    const float Next = Aether::AfterDamage(Health, Amount, Defense,
        Combat && Combat->IsDodging(GetWorld()->GetTimeSeconds()));
    if (Next == Health) return false;
    Health = Next;
    OnRep_Health();
    return true;
}
