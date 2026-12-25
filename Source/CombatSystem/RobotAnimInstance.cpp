#include "RobotAnimInstance.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

void URobotAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (const ACombatForgeCharacter* Player = Cast<ACombatForgeCharacter>(TryGetPawnOwner()))
	{
		Speed = Player->GetVelocity().Size2D();
		bAirborne = Player->GetCharacterMovement()->IsFalling();
		bRising = Player->GetVelocity().Z > 0;
		bGuarding = Player->GetCharacterState().CurrentStateTag == CombatForgeTags::CombatForge_State_Guard;
	}
}
