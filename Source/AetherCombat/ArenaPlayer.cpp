#include "ArenaFighter.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TimerManager.h"

void AArenaPlayer::PawnClientRestart()
{
    Super::PawnClientRestart();
#if !UE_BUILD_SHIPPING
    if (IsLocallyControlled() && FParse::Param(FCommandLine::Get(), TEXT("ArenaSmoke")))
        GetWorldTimerManager().SetTimer(SmokeTimer, this, &AArenaPlayer::Strike, .6f, true);
#endif
}

AArenaPlayer::AArenaPlayer()
{
    auto* Arm = CreateDefaultSubobject<USpringArmComponent>("Orbit");
    Arm->SetupAttachment(RootComponent);
    Arm->bUsePawnControlRotation = true;
    Arm->TargetArmLength = 420;
    Arm->TargetOffset = FVector(0,0,75);
    auto* View = CreateDefaultSubobject<UCameraComponent>("View");
    View->SetupAttachment(Arm, USpringArmComponent::SocketName);
}

void AArenaPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Advance", this, &AArenaPlayer::Forward);
    Input->BindAxis("Strafe", this, &AArenaPlayer::Right);
    Input->BindAxis("OrbitYaw", this, &AArenaPlayer::Turn);
    Input->BindAxis("OrbitPitch", this, &AArenaPlayer::Pitch);
    Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AArenaPlayer::Leap);
    Input->BindKey(EKeys::SpaceBar, IE_Released, this, &AArenaPlayer::StopJumping);
    Input->BindKey(EKeys::LeftShift, IE_Pressed, this, &AArenaPlayer::Sprint);
    Input->BindKey(EKeys::LeftShift, IE_Released, this, &AArenaPlayer::Walk);
    Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AArenaPlayer::Strike);
    Input->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AArenaPlayer::Dodge);
    Input->BindKey(EKeys::Q, IE_Pressed, this, &AArenaPlayer::Burst);
    Input->BindKey(EKeys::E, IE_Pressed, this, &AArenaPlayer::Focus);
}

void AArenaPlayer::Forward(float Axis)
{
    AddMovementInput(FRotator(0,GetControlRotation().Yaw,0).Vector(), Axis);
}
void AArenaPlayer::Right(float Axis)
{
    AddMovementInput(FRotator(0,GetControlRotation().Yaw + 90,0).Vector(), Axis);
}
void AArenaPlayer::Turn(float Axis) { AddControllerYawInput(Axis); }
void AArenaPlayer::Pitch(float Axis) { AddControllerPitchInput(Axis); }
void AArenaPlayer::Leap() { if (!Health->IsDead()) Jump(); }
void AArenaPlayer::Strike() { ServerAction(0); }
void AArenaPlayer::Dodge() { ServerAction(1); }
void AArenaPlayer::Burst() { ServerAction(2); }
void AArenaPlayer::Focus() { ServerAction(3); }

void AArenaPlayer::ServerAction_Implementation(uint8 Kind)
{
    Combat->Execute(static_cast<Aether::Action>(Kind));
}

void AArenaPlayer::Sprint()
{
    if (Health->IsDead()) return;
    GetCharacterMovement()->MaxWalkSpeed = 800;
    ServerSprint(true);
}

void AArenaPlayer::Walk()
{
    GetCharacterMovement()->MaxWalkSpeed = 500;
    ServerSprint(false);
}

void AArenaPlayer::ServerSprint_Implementation(bool bHeld)
{
    if (!Health->IsDead()) GetCharacterMovement()->MaxWalkSpeed = bHeld ? 800 : 500;
}
