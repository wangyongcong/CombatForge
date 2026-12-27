// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskLook.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameFramework/Controller.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskLook)

FCombatForgeTaskLook::FCombatForgeTaskLook()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskLook::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (CharacterState->bIsLockedOn)
	{
		AActor* Target = CharacterState->LockedOnTarget;
		if (Target != nullptr && Character->Controller != nullptr && DeltaTime > 0.0f)
		{
			const FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
			const FRotator TargetRotation = ToTarget.ToOrientationRotator();
			const FRotator CurrentRotation = Character->Controller->GetControlRotation();
			const float CameraTurnSpeed = LockOnCameraTurnSpeed > 0.0f ? LockOnCameraTurnSpeed : 540.0f;
			const float MaxTurn = CameraTurnSpeed * DeltaTime;
			Character->Controller->SetControlRotation(FRotator(
				FMath::FixedTurn(CurrentRotation.Pitch, FMath::DegreesToRadians(LockOnCameraPitch), MaxTurn),
				FMath::FixedTurn(CurrentRotation.Yaw, TargetRotation.Yaw, MaxTurn),
				0.0f));
		}
	}
	else
	{
		if (CharacterState->bHasLookInput)
		{
			Character->AddControllerYawInput(CharacterState->LookInput.X);
			Character->AddControllerPitchInput(CharacterState->LookInput.Y);
		}
	}

	return EStateTreeRunStatus::Running;
}
