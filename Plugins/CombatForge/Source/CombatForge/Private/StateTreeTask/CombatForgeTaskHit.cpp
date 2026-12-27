// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskHit.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "ChooserFunctionLibrary.h"
#include "Common/CombatForgeUtility.h"
#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskHit)

FCombatForgeTaskHit::FCombatForgeTaskHit()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskHit::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (bUseWeaponBasedReactionVariants && CharacterState == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	FCombatForgeHitQuery HitQuery;
	HitQuery.HitTags = FGameplayTagContainer(InstanceData.HitData.HitTag);
	if (bUseWeaponBasedReactionVariants)
	{
		HitQuery.HitDirection = CombatForgeUtility::CalculateCardinalHitDirection(
			*Character, InstanceData.HitData.HitNormal, InstanceData.SourceActor);
		HitQuery.Variant = CharacterState->GetNextHitReactionVariant();
		HitQuery.EquippedWeapon = CharacterState->EquippedWeapon;
	}
	else
	{
		HitQuery.HitDirection = CombatForgeUtility::CalculateHitDirection(
			*Character, InstanceData.HitData.HitNormal, InstanceData.SourceActor);
	}

	UAnimMontage* Montage = ResolveMontage(HitQuery);
	if (Montage == nullptr)
	{
		UE_LOG(LogCombatForge, Warning, TEXT("Hit task could not resolve a montage for hit tag %s, direction %s."),
			*InstanceData.HitData.HitTag.ToString(),
			*StaticEnum<ECombatForgeDirection>()->GetValueAsString(HitQuery.HitDirection));
		return EStateTreeRunStatus::Failed;
	}

	UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	const float Duration = AnimInstance->Montage_Play(Montage, 1.0f);
	if (Duration <= 0.0f)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (bUseWeaponBasedReactionVariants)
	{
		CharacterState->AdvanceHitReactionVariant();
	}

	InstanceData.AnimInstance = AnimInstance;
	InstanceData.PlayingMontage = Montage;

	Knockback.Apply(*Character, InstanceData.HitData, InstanceData.SourceActor);

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskHit::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)DeltaTime;

	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* PlayingMontage = InstanceData.PlayingMontage.Get();
	if (AnimInstance == nullptr || PlayingMontage == nullptr)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	return (AnimInstance->Montage_IsPlaying(PlayingMontage) || AnimInstance->Montage_IsActive(PlayingMontage))
		? EStateTreeRunStatus::Running
		: EStateTreeRunStatus::Succeeded;
}

void FCombatForgeTaskHit::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* PlayingMontage = InstanceData.PlayingMontage.Get();

	if (AnimInstance != nullptr && PlayingMontage != nullptr)
	{
		const bool bMontagePlaying = AnimInstance->Montage_IsPlaying(PlayingMontage);
		const bool bMontageActive = AnimInstance->Montage_IsActive(PlayingMontage);
		if (bMontagePlaying || bMontageActive)
		{
			AnimInstance->Montage_Stop(0.0f, PlayingMontage);
		}
	}

	InstanceData.AnimInstance = nullptr;
	InstanceData.PlayingMontage = nullptr;

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

UAnimMontage* FCombatForgeTaskHit::ResolveMontage(FCombatForgeHitQuery& HitQuery) const
{
	if (HitReactionMontageChooser == nullptr)
	{
		return nullptr;
	}

	// Struct params are stored by reference, so HitQuery must outlive ChooserContext.
	FChooserEvaluationContext ChooserContext;
	ChooserContext.AddStructParam(HitQuery);

	const FInstancedStruct ChooserStruct = UChooserFunctionLibrary::MakeEvaluateChooser(HitReactionMontageChooser);
	return Cast<UAnimMontage>(UChooserFunctionLibrary::EvaluateObjectChooserBase(
		ChooserContext, ChooserStruct, UAnimMontage::StaticClass()));
}
