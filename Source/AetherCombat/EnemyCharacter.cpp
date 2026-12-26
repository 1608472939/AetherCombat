#include "ArenaFighter.h"
#include "ArenaAI.h"
#include "GameFramework/CharacterMovementComponent.h"

AEnemyCharacter::AEnemyCharacter()
{
    bEnemy = true;
    AIControllerClass = AArenaAI::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    GetCharacterMovement()->MaxWalkSpeed = 235;
}
