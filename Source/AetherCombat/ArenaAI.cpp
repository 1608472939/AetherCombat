#include "ArenaAI.h"
#include "Navigation/PathFollowingComponent.h"
#include "AetherCombat.h"
#include "ArenaMode.h"
#include "ArenaFighter.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
const FName TargetKey(TEXT("TargetActor"));
}

UBehaviorTree* AArenaAI::BuildTree(UObject* Outer)
{
    using Step = UArenaDecision::EStep;
    auto* Tree = NewObject<UBehaviorTree>(Outer);
    auto* Data = NewObject<UBlackboardData>(Tree);
    auto& Key = Data->Keys.AddDefaulted_GetRef();
    Key.EntryName = TargetKey;
    Key.KeyType = NewObject<UBlackboardKeyType_Object>(Data);
    Tree->BlackboardAsset = Data;
    auto* Root = NewObject<UBTComposite_Sequence>(Tree);
    Tree->RootNode = Root;
    auto Add = [Tree](UBTCompositeNode* Parent, Step Op)
    {
        auto* Task = NewObject<UArenaDecision>(Tree);
        Task->Step = uint8(Op);
        Parent->Children.AddDefaulted_GetRef().ChildTask = Task;
    };
    auto* Delay = NewObject<UBTTask_Wait>(Tree);
    const bool Fast = FParse::Param(FCommandLine::Get(), TEXT("ArenaFastAI"));
    Delay->WaitTime = Fast ? .025f : .2f;
    Delay->RandomDeviation = Fast ? .002f : .03f;
    Root->Children.AddDefaulted_GetRef().ChildTask = Delay;
    Add(Root, Step::Sense);
    auto* Choice = NewObject<UBTComposite_Selector>(Tree);
    Root->Children.AddDefaulted_GetRef().ChildComposite = Choice;
    Add(Choice, Step::Attack);
    Add(Choice, Step::Chase);
    Add(Choice, Step::Patrol);
    return Tree;
}

void AArenaAI::OnPossess(APawn* PawnToControl)
{
    Super::OnPossess(PawnToControl);
    Home = PawnToControl->GetActorLocation();
    auto* Mode = GetWorld()->GetAuthGameMode<AArenaMode>();
    if (!Mode || !RunBehaviorTree(Mode->EnemyTree))
        UE_LOG(LogAetherCombat, Error, TEXT("Could not start enemy tree"));
}

EBTNodeResult::Type UArenaDecision::ExecuteTask(UBehaviorTreeComponent& Tree, uint8* Memory)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Aether_EnemyDecision);
    auto* AI = Cast<AArenaAI>(Tree.GetAIOwner());
    auto* Self = AI ? Cast<AEnemyCharacter>(AI->GetPawn()) : nullptr;
    auto* Board = Tree.GetBlackboardComponent();
    if (!Self || !Board || Self->Health->IsDead()) return EBTNodeResult::Failed;
    auto* World = Self->GetWorld();
    const FVector Here = Self->GetActorLocation();
    const EStep Op = EStep(Step);
    if (Op == EStep::Sense)
    {
        AArenaPlayer* Best = nullptr;
        double RangeSq = 1150.0 * 1150.0;
        for (auto It = World->GetPlayerControllerIterator(); It; ++It)
        {
            auto* P = It->IsValid() ? Cast<AArenaPlayer>(It->Get()->GetPawn()) : nullptr;
            if (!P || P->Health->IsDead()) continue;
            const double Sq = FVector::DistSquared2D(Here,P->GetActorLocation());
            if (Sq < RangeSq) { RangeSq = Sq; Best = P; }
        }
        Board->SetValueAsObject(TargetKey, Best);
        return EBTNodeResult::Succeeded;
    }
    auto* Target = Cast<AArenaPlayer>(Board->GetValueAsObject(TargetKey));
    if (Op == EStep::Patrol)
    {
        if (AI->GetMoveStatus() == EPathFollowingStatus::Idle || AI->Pursuit.IsValid())
        {
            AI->Pursuit.Reset();
            AI->PatrolSide *= -1;
            AI->MoveToLocation(AI->Home + FVector(0,200*AI->PatrolSide,0),35,false);
        }
        return EBTNodeResult::Succeeded;
    }
    if (!Target) return EBTNodeResult::Failed;
    if (Op == EStep::Chase)
    {
        if (AI->Pursuit.Get() != Target || AI->GetMoveStatus() == EPathFollowingStatus::Idle)
        {
            AI->Pursuit = Target;
            AI->MoveToActor(Target,55,false,true,true,nullptr,false);
        }
        return EBTNodeResult::Succeeded;
    }
    const FVector Goal = Target->GetActorLocation();
    if (FVector::Dist2D(Here,Goal) > 155 ||
        World->LineTraceTestByChannel(Here,Goal,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Self)))
        return EBTNodeResult::Failed;
    AI->StopMovement();
    Self->SetActorRotation((Goal-Here).GetSafeNormal2D().Rotation());
    const double Now = World->GetTimeSeconds();
    if (Now >= AI->AttackAt && Self->Combat->Execute(Aether::Action::Strike))
        AI->AttackAt = Now + 1.6;
    return EBTNodeResult::Succeeded;
}
