#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ArenaAI.generated.h"

UCLASS()
class AArenaAI : public AAIController
{
    GENERATED_BODY()
public:
    static UBehaviorTree* BuildTree(UObject* Outer);
    virtual void OnPossess(APawn* PawnToControl) override;
    FVector Home;
    TWeakObjectPtr<AActor> Pursuit;
    double AttackAt = 0;
    int PatrolSide = 1;
};

UCLASS()
class UArenaDecision : public UBTTaskNode
{
    GENERATED_BODY()
public:
    enum class EStep : uint8 { Sense, Attack, Chase, Patrol };
    UPROPERTY()
    uint8 Step = 0;
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& Tree, uint8* Memory) override;
};
