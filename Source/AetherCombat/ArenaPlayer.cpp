#include "ArenaFighter.h"
#include "ArenaMovement.h"
#include "Attribute/AttributeComponent.h"
#include "Combat/CombatComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "AetherCombat.h"

void AArenaPlayer::PawnClientRestart()
{
    Super::PawnClientRestart();
#if !UE_BUILD_SHIPPING
    if (IsLocallyControlled())
    {
        bExercise = FParse::Param(FCommandLine::Get(), TEXT("ArenaExercise"));
        bCapture = FParse::Param(FCommandLine::Get(), TEXT("ArenaCapture"));
    }
    if (IsLocallyControlled() && FParse::Param(FCommandLine::Get(), TEXT("ArenaSmoke")))
        GetWorldTimerManager().SetTimer(SmokeTimer, this, &AArenaPlayer::Strike, .6f, true);
#endif
}

void AArenaPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if !UE_BUILD_SHIPPING
    if (!IsLocallyControlled() || Health->IsDead() || (!bExercise && !bCapture)) return;
    const float Previous = Elapsed;
    Elapsed += DeltaSeconds;
    if (bCapture && Elapsed >= 3.25f)
    {
        bCapture = false;
        FScreenshotRequest::RequestScreenshot(TEXT("ArenaPreview.png"),false,false);
    }
    if (!bExercise) return;
    if (Previous < .25f && Elapsed >= .25f) Sprint();
    if (Elapsed >= .25f && Elapsed < .85f) Forward(1);
    if (Previous < .85f && Elapsed >= .85f) { Walk(); Focus(); }
    if (Previous < 1.7f && Elapsed >= 1.7f) Burst();
    if (Previous < 2.6f && Elapsed >= 2.6f)
    {
        Dodge();
        bExercise = false;
        GetWorldTimerManager().SetTimer(SmokeTimer,this,&AArenaPlayer::Strike,.6f,true);
    }
#endif
}

AArenaPlayer::AArenaPlayer(const FObjectInitializer& Init)
    : Super(Init.SetDefaultSubobjectClass<UArenaMovement>(ACharacter::CharacterMovementComponentName))
{
    auto* Arm = CreateDefaultSubobject<USpringArmComponent>("Orbit");
    Arm->SetupAttachment(RootComponent);
    Arm->bUsePawnControlRotation = true;
    Arm->TargetArmLength = 420;
    Arm->TargetOffset = FVector(0,0,95);
    Arm->SocketOffset = FVector(0,72,0);
    auto* View = CreateDefaultSubobject<UCameraComponent>("View");
    View->SetupAttachment(Arm, USpringArmComponent::SocketName);
    View->SetRelativeRotation(FRotator(-7,0,0));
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
    const bool bAccepted = Combat->Execute(static_cast<Aether::Action>(Kind));
    if (bAccepted && Kind != 0)
        UE_LOG(LogAetherCombat,Verbose,TEXT("Skill %u accepted energy=%d"),Kind,Combat->GetEnergy());
}

void AArenaPlayer::Sprint()
{
    if (Health->IsDead()) return;
    CastChecked<UArenaMovement>(GetCharacterMovement())->bSprintHeld = true;
}

void AArenaPlayer::Walk()
{
    CastChecked<UArenaMovement>(GetCharacterMovement())->bSprintHeld = false;
}
