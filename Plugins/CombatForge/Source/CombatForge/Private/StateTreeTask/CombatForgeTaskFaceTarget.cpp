// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskFaceTarget.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskFaceTarget)

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_TaskFaceTarget, "CombatForge.Source.TaskFaceTarget");

FCombatForgeTaskFaceTarget::FCombatForgeTaskFaceTarget()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskFaceTarget::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}
	return UpdateFacing(Context);
}

EStateTreeRunStatus FCombatForgeTaskFaceTarget::Tick(FStateTreeExecutionContext& Context, const float) const
{
	return UpdateFacing(Context);
}

void FCombatForgeTaskFaceTarget::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		InstanceData.Character->ClearFacingRequest(InstanceData.SourceTag);
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskFaceTarget::UpdateFacing(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	AActor* Target = IsValid(InstanceData.TargetActor) ? InstanceData.TargetActor.Get() : nullptr;
	if (Target == nullptr && !IsValid(CharacterState->LockedOnTarget))
	{
		Character->ClearFacingRequest(InstanceData.SourceTag);
		return EStateTreeRunStatus::Running;
	}

	const EFacingTargetType TargetType = Target ? EFacingTargetType::ExplicitActor : EFacingTargetType::LockedOnTarget;
	const FCombatForgeFacingRequest& ActiveRequest = CharacterState->FacingRequest;
	if (ActiveRequest.bActive && ActiveRequest.SourceTag == InstanceData.SourceTag
		&& ActiveRequest.TargetType == TargetType && ActiveRequest.TargetActor.Get() == Target)
	{
		return EStateTreeRunStatus::Running;
	}

	FCombatForgeFacingRequest Request;
	Request.SourceTag = InstanceData.SourceTag;
	Request.TargetType = TargetType;
	Request.TargetActor = Target;
	Request.FacingSocketName = InstanceData.FacingSocketName;
	Request.TurnMode = InstanceData.TurnMode;
	Request.TurnSpeed = InstanceData.FacingTurnSpeed;
	Request.DecayRate = InstanceData.FacingDecayRate;
	Request.ToleranceDegrees = InstanceData.FacingToleranceDegrees;
	Request.Priority = InstanceData.Priority;
	Character->RequestFacing(Request);

	return EStateTreeRunStatus::Running;
}
