#include "Combat/CombatComponent.h"
#include "Attribute/AttributeComponent.h"
#include "ArenaFighter.h"
#include "AetherCombat.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(StrikeTag,"Action.Strike");
UE_DEFINE_GAMEPLAY_TAG_STATIC(DodgeTag,"Action.Dodge");
UE_DEFINE_GAMEPLAY_TAG_STATIC(BurstTag,"Action.Burst");
UE_DEFINE_GAMEPLAY_TAG_STATIC(FocusTag,"Action.Focus");
UE_DEFINE_GAMEPLAY_TAG_STATIC(ImmuneTag,"Status.Immune");
UE_DEFINE_GAMEPLAY_TAG_STATIC(BuffTag,"Status.Empowered");
UE_DEFINE_GAMEPLAY_TAG_STATIC(WeakTag,"Status.Weakened");

void UCombatComponent::PublishState()
{
    static_assert(UE_ARRAY_COUNT(ReadyAt) == int(Aether::Action::Count));
    static_assert(UE_ARRAY_COUNT(EffectEnds) == int(Aether::Effect::Count));
    for (int i=0; i<int(Aether::Action::Count); ++i) ReadyAt[i] = State.Ready[i];
    for (int i=0; i<int(Aether::Effect::Count); ++i) EffectEnds[i] = State.Effects.Ends[i];
    LockedUntil = State.BusyUntil;
    ActiveAction = uint8(State.Current);
}

double UCombatComponent::Remaining(Aether::Action Skill, double Now) const
{
    return Skill < Aether::Action::Count ? FMath::Max(0.,ReadyAt[int(Skill)]-Now) : 0.;
}

FGameplayTagContainer UCombatComponent::ActiveTags(double Now) const
{
    const FGameplayTag Actions[] = {StrikeTag,DodgeTag,BurstTag,FocusTag};
    const FGameplayTag Effects[] = {ImmuneTag,BuffTag,WeakTag};
    FGameplayTagContainer Tags;
    if (Now < LockedUntil && ActiveAction < UE_ARRAY_COUNT(Actions))
        Tags.AddTag(Actions[ActiveAction]);
    for (int i=0; i<int(UE_ARRAY_COUNT(Effects)); ++i)
        if (Now < EffectEnds[i]) Tags.AddTag(Effects[i]);
    return Tags;
}

UCombatComponent::UCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UCombatComponent, Energy, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UCombatComponent, ReadyAt, COND_OwnerOnly);
    DOREPLIFETIME(UCombatComponent, EffectEnds);
    DOREPLIFETIME(UCombatComponent, LockedUntil);
    DOREPLIFETIME(UCombatComponent, ActiveAction);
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
    PublishState();

    Fighter->ShowAction(uint8(Kind), State.Combo);
    if (Kind == Aether::Action::Dodge)
        Fighter->LaunchCharacter(Fighter->GetActorForwardVector() * 950, true, false);
    const float Power = State.Power(Kind, Now);
    if (Power > 0) Sweep(Kind, Power * Fighter->Health->GetAttackScale());
    return true;
}

void UCombatComponent::Sweep(Aether::Action Kind, float Damage)
{
    const auto& Skill = Aether::Abilities[int(Kind)];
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
            if (Other && Kind == Aether::Action::Burst && !Attributes->IsDead())
            {
                Other->Combat->State.Effects.Grant(Aether::Effect::Weaken,GetWorld()->GetTimeSeconds(),3.);
                Other->Combat->PublishState();
            }
            UE_LOG(LogAetherCombat, Log, TEXT("%s hit %s, HP %.0f"),
                *Attacker->GetName(), *Target->GetName(), Attributes->GetCurrentHealth());
            if (Other) Other->ShowAction(4, 0);
        }
    }
}
