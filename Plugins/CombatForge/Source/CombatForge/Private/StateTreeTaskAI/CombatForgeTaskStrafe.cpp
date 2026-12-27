// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskStrafe.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskStrafe)

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_TaskStrafe, "CombatForge.Source.TaskStrafe");

FCombatForgeTaskStrafe::FCombatForgeTaskStrafe()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskStrafe::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.Character->SetStrafeMovementMode(true);
	return UpdateFacing(Context);
}

EStateTreeRunStatus FCombatForgeTaskStrafe::Tick(FStateTreeExecutionContext& Context, float) const
{
	return UpdateFacing(Context);
}

void FCombatForgeTaskStrafe::ExitState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		InstanceData.Character->ClearFacingRequest(InstanceData.SourceTag);
		InstanceData.Character->SetStrafeMovementMode(false);
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskStrafe::UpdateFacing(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	AActor* Target = CharacterState->LockedOnTarget.Get();
	if (Target == nullptr)
	{
		Character->ClearFacingRequest(InstanceData.SourceTag);
		return EStateTreeRunStatus::Running;
	}

	const FCombatForgeFacingRequest& ActiveRequest = CharacterState->FacingRequest;
	if (ActiveRequest.bActive && ActiveRequest.SourceTag == InstanceData.SourceTag)
	{
		return EStateTreeRunStatus::Running;
	}

	FCombatForgeFacingRequest Request;
	Request.SourceTag = InstanceData.SourceTag;
	Request.TargetType = EFacingTargetType::LockedOnTarget;
	Request.TurnMode = InstanceData.TurnMode;
	Request.TurnSpeed = InstanceData.FacingTurnSpeed;
	Request.DecayRate = InstanceData.FacingDecayRate;
	Request.ToleranceDegrees = InstanceData.FacingToleranceDegrees;
	Request.Priority = InstanceData.Priority;
	Character->RequestFacing(Request);

	return EStateTreeRunStatus::Running;
}
