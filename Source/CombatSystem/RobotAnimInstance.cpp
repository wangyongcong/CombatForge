#include "RobotAnimInstance.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"

void URobotAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (const ACombatForgeCharacter* Player = Cast<ACombatForgeCharacter>(TryGetPawnOwner()))
	{
		Player->GetSharedCharacterState()->UpdateAnimState(Locomotion);
		Speed = Locomotion.PlanarSpeedCmPerSecond;
		bAirborne = Locomotion.bIsFalling;
		bRising = Locomotion.Velocity.Z > 0;
		bGuarding = Player->GetCharacterState().CurrentStateTag == CombatForgeTags::CombatForge_State_Guard;
	}
}
