// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskGuardReaction.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "ChooserFunctionLibrary.h"
#include "CombatForge.h"
#include "Common/CombatForgeUtility.h"
#include "Framework/CombatForgeCharacter.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskGuardReaction)

FCombatForgeTaskGuardReaction::FCombatForgeTaskGuardReaction()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	// A guard event may transition back to this same state. Re-enter the task
	// so the previous montage is stopped and a new direction-specific montage is selected.
	bShouldStateChangeOnReselect = true;
}

EStateTreeRunStatus FCombatForgeTaskGuardReaction::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr || Character->GetMesh() == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	FCombatForgeGuardReactionQuery Query;
	Query.HitDirection = GuardResult == ECombatForgeGuardResult::Normal
		? CombatForgeUtility::CalculateGuardHitDirection(
			*Character,
			InstanceData.HitData.HitLocation,
			InstanceData.HitData.HitNormal,
			InstanceData.SourceActor)
		: CombatForgeUtility::CalculateHitDirection(
			*Character,
			InstanceData.HitData.HitNormal,
			InstanceData.SourceActor);
	Query.GuardResult = GuardResult;
	Query.EquippedWeapon = Character->GetSharedCharacterState()->EquippedWeapon;

	UAnimMontage* Montage = ResolveMontage(Query);
	if (Montage == nullptr)
	{
		UE_LOG(LogCombatForge, Warning,
			TEXT("Guard reaction could not resolve a montage for result %s, direction %s, weapon %s."),
			*StaticEnum<ECombatForgeGuardResult>()->GetValueAsString(Query.GuardResult),
			*StaticEnum<ECombatForgeDirection>()->GetValueAsString(Query.HitDirection),
			*Query.EquippedWeapon.ToString());
		return EStateTreeRunStatus::Failed;
	}

	UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.PreviousMontage = AnimInstance->GetCurrentActiveMontage();
	InstanceData.bReactionCompleted = false;
	if (AnimInstance->Montage_Play(Montage, PlayRate) <= 0.0f)
	{
		InstanceData.PreviousMontage = nullptr;
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.AnimInstance = AnimInstance;
	InstanceData.PlayingMontage = Montage;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskGuardReaction::Tick(FStateTreeExecutionContext& Context,
	const float DeltaTime) const
{
	(void)DeltaTime;

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	const UAnimMontage* Montage = InstanceData.PlayingMontage.Get();
	if (AnimInstance == nullptr || Montage == nullptr)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	// IsPlaying becomes false at the final frame even when a montage has automatic blend-out disabled.
	if (AnimInstance->Montage_IsPlaying(Montage))
	{
		return EStateTreeRunStatus::Running;
	}

	InstanceData.bReactionCompleted = true;
	return EStateTreeRunStatus::Succeeded;
}

void FCombatForgeTaskGuardReaction::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* Montage = InstanceData.PlayingMontage.Get();
	if (AnimInstance != nullptr && Montage != nullptr && AnimInstance->Montage_IsPlaying(Montage))
	{
		AnimInstance->Montage_Stop(InterruptedBlendOutTime, Montage);
	}

	UAnimMontage* PreviousMontage = InstanceData.PreviousMontage.Get();
	if (bResumePreviousMontage && InstanceData.bReactionCompleted
		&& AnimInstance != nullptr && PreviousMontage != nullptr && PreviousMontage != Montage
		&& AnimInstance->Montage_Play(PreviousMontage) > 0.0f)
	{
		if (!ResumeSection.IsNone() && PreviousMontage->IsValidSectionName(ResumeSection))
		{
			AnimInstance->Montage_JumpToSection(ResumeSection, PreviousMontage);
		}
	}

	InstanceData.AnimInstance = nullptr;
	InstanceData.PlayingMontage = nullptr;
	InstanceData.PreviousMontage = nullptr;
	InstanceData.bReactionCompleted = false;
	FCombatForgeTaskBase::ExitState(Context, Transition);
}

UAnimMontage* FCombatForgeTaskGuardReaction::ResolveMontage(FCombatForgeGuardReactionQuery& Query) const
{
	if (ReactionChooser == nullptr)
	{
		return nullptr;
	}

	FChooserEvaluationContext ChooserContext;
	ChooserContext.AddStructParam(Query);

	const FInstancedStruct ChooserStruct = UChooserFunctionLibrary::MakeEvaluateChooser(ReactionChooser);
	return Cast<UAnimMontage>(UChooserFunctionLibrary::EvaluateObjectChooserBase(
		ChooserContext, ChooserStruct, UAnimMontage::StaticClass()));
}
