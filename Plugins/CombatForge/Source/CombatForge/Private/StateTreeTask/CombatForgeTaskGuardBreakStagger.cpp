// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskGuardBreakStagger.h"

#include "Animation/AnimInstance.h"
#include "ChooserFunctionLibrary.h"
#include "Framework/CombatForgeGuardReactionTypes.h"
#include "Animation/AnimMontage.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "StateTreeEvents.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskGuardBreakStagger)

FCombatForgeTaskGuardBreakStagger::FCombatForgeTaskGuardBreakStagger()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskGuardBreakStagger::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr || Character->GetMesh() == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!GuardBreakMontageChooser)
	{
		return EStateTreeRunStatus::Failed;
	}

	FCombatForgeGuardReactionQuery Query;
	Query.GuardResult = ECombatForgeGuardResult::Broken;
	Query.EquippedWeapon = Character->GetSharedCharacterState()->EquippedWeapon;
	FChooserEvaluationContext ChooserContext;
	ChooserContext.AddStructParam(Query);
	const FInstancedStruct Chooser = UChooserFunctionLibrary::MakeEvaluateChooser(GuardBreakMontageChooser);
	UAnimMontage* Montage = Cast<UAnimMontage>(UChooserFunctionLibrary::EvaluateObjectChooserBase(
		ChooserContext, Chooser, UAnimMontage::StaticClass()));
	if (Montage == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!Montage->IsValidSectionName(LoopSection) || !Montage->IsValidSectionName(ExitSection))
	{
		return EStateTreeRunStatus::Failed;
	}

	UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr || AnimInstance->Montage_Play(Montage) <= 0.0f)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.AnimInstance = AnimInstance;
	InstanceData.PlayingMontage = Montage;
	InstanceData.ElapsedTime = 0.0f;
	InstanceData.bExitRequested = false;

	float StartPosition = 0.0f;
	if (Montage->IsValidSectionName(StartSection))
	{
		const int32 StartSectionIndex = Montage->GetSectionIndex(StartSection);
		float StartSectionEnd = 0.0f;
		Montage->GetSectionStartAndEndTime(StartSectionIndex, StartPosition, StartSectionEnd);
	}

	const int32 LoopSectionIndex = Montage->GetSectionIndex(LoopSection);
	float LoopPosition = 0.0f;
	float LoopSectionEnd = 0.0f;
	Montage->GetSectionStartAndEndTime(LoopSectionIndex, LoopPosition, LoopSectionEnd);
	InstanceData.ExitRequestTime = FMath::Max(0.0f, LoopPosition - StartPosition) + StaggerDuration;

	if (Montage->IsValidSectionName(StartSection))
	{
		AnimInstance->Montage_JumpToSection(StartSection, Montage);
		AnimInstance->Montage_SetNextSection(StartSection, LoopSection, Montage);
	}
	AnimInstance->Montage_SetNextSection(LoopSection, LoopSection, Montage);
	AnimInstance->Montage_SetNextSection(ExitSection, NAME_None, Montage);

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskGuardBreakStagger::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* Montage = InstanceData.PlayingMontage.Get();
	if (AnimInstance == nullptr || Montage == nullptr)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	// A montage can remain active at its final frame when Enable Auto Blend Out is disabled.
	// In that case it is no longer playing, and the guard-break state must still be allowed to finish.
	if (!AnimInstance->Montage_IsPlaying(Montage))
	{
		return EStateTreeRunStatus::Succeeded;
	}

	if (!InstanceData.bExitRequested)
	{
		InstanceData.ElapsedTime += DeltaTime;
		if (InstanceData.ElapsedTime >= InstanceData.ExitRequestTime || (bExitOnDamage && HasDamageHit(Context)))
		{
			AnimInstance->Montage_JumpToSection(ExitSection, Montage);
			InstanceData.bExitRequested = true;
		}
	}

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskGuardBreakStagger::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* Montage = InstanceData.PlayingMontage.Get();
	if (AnimInstance != nullptr && Montage != nullptr
		&& (AnimInstance->Montage_IsPlaying(Montage) || AnimInstance->Montage_IsActive(Montage)))
	{
		AnimInstance->Montage_Stop(InterruptedBlendOutTime, Montage);
	}

	InstanceData.AnimInstance = nullptr;
	InstanceData.PlayingMontage = nullptr;
	InstanceData.ElapsedTime = 0.0f;
	InstanceData.ExitRequestTime = 0.0f;
	InstanceData.bExitRequested = false;

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

bool FCombatForgeTaskGuardBreakStagger::HasDamageHit(FStateTreeExecutionContext& Context)
{
	for (const FStateTreeSharedEvent& Event : Context.GetEventsToProcessView())
	{
		if (!Event.IsValid() || Event->Tag != CombatForgeTags::CombatForge_Event_Hit)
		{
			continue;
		}

		const FCombatForgeHitEventPayload* HitPayload = Event->Payload.GetPtr<FCombatForgeHitEventPayload>();
		if (HitPayload != nullptr && HitPayload->Damage > 0.0f)
		{
			return true;
		}
	}

	return false;
}
