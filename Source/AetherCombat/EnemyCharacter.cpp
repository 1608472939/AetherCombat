#include "ArenaFighter.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"

AEnemyCharacter::AEnemyCharacter()
{
    bEnemy = true;
    AutoPossessAI = EAutoPossessAI::Disabled;
    GetCharacterMovement()->bRunPhysicsWithNoController = true;
    GetCharacterMovement()->MaxWalkSpeed = 235;
    GetCharacterMovement()->GroundFriction = 0;
    GetCharacterMovement()->BrakingDecelerationWalking = 0;
}

void AEnemyCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    HomePosition = Destination = GetActorLocation();
    GetWorldTimerManager().SetTimer(Brain, this, &AEnemyCharacter::Think, .2f, true,
        FMath::FRandRange(.01f, .2f));
}

void AEnemyCharacter::Think()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Aether_EnemyDecision);
    if (Health->IsDead()) return;
    const FVector Here = GetActorLocation();
    double Nearest = 1150;
    AArenaPlayer* Target = nullptr;
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        if (!It->IsValid()) continue;
        auto* Candidate = Cast<AArenaPlayer>(It->Get()->GetPawn());
        if (!Candidate || Candidate->Health->IsDead()) continue;
        const double Distance = FVector::Dist2D(Here, Candidate->GetActorLocation());
        if (Distance < Nearest)
        {
            Nearest = Distance;
            Target = Candidate;
        }
    }
    if (Target) Destination = Target->GetActorLocation();
    else if (FVector::Dist2D(Here,Destination) < 80 || FVector::Dist2D(HomePosition,Destination) > 250)
    {
        PatrolSide *= -1;
        Destination = HomePosition + FVector(0,200*PatrolSide,0);
    }
    const FVector Dir = (Destination - Here).GetSafeNormal2D();
    const double Now = GetWorld()->GetTimeSeconds();
    if (Target && Nearest < 155)
    {
        GetCharacterMovement()->StopMovementImmediately();
        SetActorRotation(Dir.Rotation());
        if (Now >= AttackAt)
        {
            Combat->Execute(Aether::Action::Strike);
            AttackAt = Now + 1.6;
        }
    }
    else
    {
        GetCharacterMovement()->Velocity = Dir * 235;
        SetActorRotation(Dir.Rotation());
    }
}
