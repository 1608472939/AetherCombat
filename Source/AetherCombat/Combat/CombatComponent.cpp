#include "Combat/CombatComponent.h"
#include "Attribute/AttributeComponent.h"
#include "ArenaFighter.h"
#include "AetherCombat.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UCombatComponent::UCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UCombatComponent, Energy, COND_OwnerOnly);
}

void UCombatComponent::BeginPlay()
{
    Super::BeginPlay();
    if (GetOwner()->HasAuthority())
        GetWorld()->GetTimerManager().SetTimer(RegenTimer, this, &UCombatComponent::Regenerate, 0.5f, true);
}

void UCombatComponent::Regenerate()
{
    Energy = FMath::Min(100, Energy + 5);
}

bool UCombatComponent::Execute(Aether::Action Kind)
{
    auto* Fighter = Cast<AArenaFighter>(GetOwner());
    if (!Fighter || !Fighter->HasAuthority() || Fighter->Health->IsDead()) return false;
    const double Now = GetWorld()->GetTimeSeconds();
    if (!State.Try(Kind, Now, Energy)) return false;

    Fighter->ShowAction(uint8(Kind), State.Combo);
    if (Kind == Aether::Action::Dodge)
        Fighter->LaunchCharacter(Fighter->GetActorForwardVector() * 950, true, false);
    const float Power = State.Power(Kind, Now);
    if (Power > 0) Sweep(Aether::Abilities[int(Kind)], Power);
    return true;
}

void UCombatComponent::Sweep(const Aether::Ability& Skill, float Damage)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Aether_MeleeSweep);
    auto* Attacker = CastChecked<AArenaFighter>(GetOwner());
    const FVector Start = Attacker->GetActorLocation();
    const FVector End = Start + Attacker->GetActorForwardVector() * Skill.Range;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Attacker);
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects,
        FCollisionShape::MakeSphere(Skill.Radius), Params);

    // A single swing can touch multiple bodies on the same actor.
    TSet<AActor*> Processed;
    for (const auto& Hit : Hits)
    {
        AActor* Target = Hit.GetActor();
        if (!IsValid(Target) || Processed.Contains(Target)) continue;
        Processed.Add(Target);
        auto* Other = Cast<AArenaFighter>(Target);
        if (Other && Other->bEnemy == Attacker->bEnemy) continue;
        auto* Attributes = Target->FindComponentByClass<UAttributeComponent>();
        if (!Attributes || Attributes->IsDead()) continue;

        FCollisionQueryParams Sight = Params;
        Sight.AddIgnoredActor(Target);
        if (GetWorld()->LineTraceTestByChannel(Start, Target->GetActorLocation(), ECC_Visibility, Sight))
            continue;
        if (Attributes->ApplyDamage(Damage))
        {
            UE_LOG(LogAetherCombat, Log, TEXT("%s hit %s, HP %.0f"),
                *Attacker->GetName(), *Target->GetName(), Attributes->GetCurrentHealth());
            if (Other) Other->ShowAction(4, 0);
        }
    }
}
