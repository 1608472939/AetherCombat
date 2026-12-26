#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ArenaMovement.generated.h"

UCLASS()
class UArenaMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    bool bSprintHeld = false;
    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};
