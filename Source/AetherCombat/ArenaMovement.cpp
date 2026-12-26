#include "ArenaMovement.h"
#include "AetherCombat.h"
#include "GameFramework/Character.h"

namespace
{
class FSprintMove final : public FSavedMove_Character
{
    bool bSprint = false;
public:
    virtual void Clear() override
    {
        FSavedMove_Character::Clear();
        bSprint = false;
    }

    virtual void SetMoveFor(ACharacter* C, float Delta, const FVector& Accel,
        FNetworkPredictionData_Client_Character& Data) override
    {
        FSavedMove_Character::SetMoveFor(C,Delta,Accel,Data);
        bSprint = CastChecked<UArenaMovement>(C->GetCharacterMovement())->bSprintHeld;
    }

    virtual uint8 GetCompressedFlags() const override
    {
        return FSavedMove_Character::GetCompressedFlags() | (bSprint ? FLAG_Custom_0 : 0);
    }

    // A press or release is a boundary, even if the acceleration did not change.
    virtual bool CanCombineWith(const FSavedMovePtr& Other, ACharacter* C, float Limit) const override
    {
        return bSprint == ((Other->GetCompressedFlags() & FLAG_Custom_0) != 0)
            && FSavedMove_Character::CanCombineWith(Other,C,Limit);
    }

    virtual void PrepMoveFor(ACharacter* C) override
    {
        FSavedMove_Character::PrepMoveFor(C);
        CastChecked<UArenaMovement>(C->GetCharacterMovement())->bSprintHeld = bSprint;
    }
};

class FSprintPrediction final : public FNetworkPredictionData_Client_Character
{
public:
    explicit FSprintPrediction(const UCharacterMovementComponent& Move)
        : FNetworkPredictionData_Client_Character(Move) {}
    virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FSprintMove()); }
};
}

float UArenaMovement::GetMaxSpeed() const
{
    if (bSprintHeld && !IsCrouching() && (IsMovingOnGround() || IsFalling())) return 800.f;
    return Super::GetMaxSpeed();
}

void UArenaMovement::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    const bool bRequested = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
    if (bRequested != bSprintHeld && CharacterOwner && CharacterOwner->HasAuthority())
        UE_LOG(LogAetherCombat,Verbose,TEXT("Server sprint input=%d"),int(bRequested));
    bSprintHeld = bRequested;
}

FNetworkPredictionData_Client* UArenaMovement::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
        const_cast<UArenaMovement*>(this)->ClientPredictionData = new FSprintPrediction(*this);
    return ClientPredictionData;
}
