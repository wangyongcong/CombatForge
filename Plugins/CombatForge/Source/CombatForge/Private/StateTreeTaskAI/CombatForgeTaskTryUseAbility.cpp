// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskTryUseAbility.h"

#include "Ability/CombatForgeGameplayAbility.h"
#include "Ability/CombatForgeAbilityActivationGate.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Components/ActorComponent.h"
#include "ChooserFunctionLibrary.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeEnemyState.h"
#include "Interface/CombatForgeTargetableInterface.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskTryUseAbility)

FCombatForgeTaskTryUseAbility::FCombatForgeTaskTryUseAbility()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;
	AbilityCommittedEvent = CombatForgeTags::CombatForge_Event_AbilityStarted;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskTryUseAbility::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AbilityChooser == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	const EStateTreeRunStatus Result = TryUseAbility(Context);
	return !InstanceData.bKeepRunning && InstanceData.PendingActivationGate == nullptr
		&& Result == EStateTreeRunStatus::Running
		? EStateTreeRunStatus::Succeeded
		: Result;
}

EStateTreeRunStatus FCombatForgeTaskTryUseAbility::Tick(FStateTreeExecutionContext& Context,
	const float) const
{
	const EStateTreeRunStatus Result = TryUseAbility(Context);
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	return !InstanceData.bKeepRunning && InstanceData.PendingActivationGate == nullptr
		&& Result == EStateTreeRunStatus::Running
		? EStateTreeRunStatus::Succeeded
		: Result;
}

void FCombatForgeTaskTryUseAbility::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (UActorComponent* GateComponent = InstanceData.PendingActivationGate)
	{
		if (ICombatForgeAbilityActivationGate* Gate = Cast<ICombatForgeAbilityActivationGate>(GateComponent))
		{
			Gate->CancelAbilityActivation(InstanceData.PendingAbilityHandle);
		}
	}
	InstanceData.PendingActivationGate = nullptr;
	InstanceData.PendingAbilityHandle = FGameplayAbilitySpecHandle();
	InstanceData.PendingAbilityTag = FGameplayTag();
	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskTryUseAbility::TryUseAbility(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (UActorComponent* GateComponent = InstanceData.PendingActivationGate)
	{
		ICombatForgeAbilityActivationGate* Gate = Cast<ICombatForgeAbilityActivationGate>(GateComponent);
		const ECombatForgeAbilityActivationGateState GateState = Gate != nullptr
			? Gate->GetAbilityActivationState(InstanceData.PendingAbilityHandle)
			: ECombatForgeAbilityActivationGateState::Failed;
		if (GateState == ECombatForgeAbilityActivationGateState::Pending)
		{
			return EStateTreeRunStatus::Running;
		}
		if (GateState == ECombatForgeAbilityActivationGateState::Activated)
		{
			RecordCommittedAbility(InstanceData, InstanceData.PendingAbilityTag);
		}
		InstanceData.PendingActivationGate = nullptr;
		InstanceData.PendingAbilityHandle = FGameplayAbilitySpecHandle();
		InstanceData.PendingAbilityTag = FGameplayTag();
		return EStateTreeRunStatus::Running;
	}
	AActor* Target = InstanceData.EnemyState != nullptr ? InstanceData.EnemyState->GetTarget() : nullptr;
	if (Target == nullptr || !Target->GetClass()->ImplementsInterface(UCombatForgeTargetableInterface::StaticClass()) || !ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(Target, InstanceData.Character))
	{
		return EStateTreeRunStatus::Running;
	}

	FGameplayTag AbilityTag;
	const FGameplayAbilitySpecHandle AbilityHandle = SelectAbility(InstanceData, AbilityTag);
	if (!AbilityHandle.IsValid())
	{
		return EStateTreeRunStatus::Running;
	}
	UE_LOG(LogCombatForge, Log, TEXT("Ability selected: owner=%s tag=%s"),
		*GetNameSafe(InstanceData.Character), *AbilityTag.ToString());

	UAbilitySystemComponent* AbilitySystemComponent = InstanceData.Character->GetAbilitySystemComponent();
	TInlineComponentArray<UActorComponent*> Components(InstanceData.Character);
	for (UActorComponent* Component : Components)
	{
		ICombatForgeAbilityActivationGate* Gate = Cast<ICombatForgeAbilityActivationGate>(Component);
		if (Gate == nullptr || !Gate->BeginAbilityActivation(AbilityHandle, AbilityTag))
		{
			continue;
		}
		const ECombatForgeAbilityActivationGateState GateState = Gate->GetAbilityActivationState(AbilityHandle);
		UE_LOG(LogCombatForge, Log, TEXT("Ability cinematic gate: owner=%s tag=%s state=%d"),
			*GetNameSafe(InstanceData.Character), *AbilityTag.ToString(), static_cast<int32>(GateState));
		if (GateState == ECombatForgeAbilityActivationGateState::Pending)
		{
			InstanceData.PendingActivationGate = Component;
			InstanceData.PendingAbilityHandle = AbilityHandle;
			InstanceData.PendingAbilityTag = AbilityTag;
		}
		else if (GateState == ECombatForgeAbilityActivationGateState::Activated)
		{
			RecordCommittedAbility(InstanceData, AbilityTag);
		}
		return EStateTreeRunStatus::Running;
	}
	const bool bActivated = AbilitySystemComponent->TryActivateAbility(AbilityHandle);
	UE_LOG(LogCombatForge, Log, TEXT("Ability direct activation: owner=%s tag=%s activated=%d"),
		*GetNameSafe(InstanceData.Character), *AbilityTag.ToString(), bActivated);
	if (bActivated)
	{
		RecordCommittedAbility(InstanceData, AbilityTag);
	}
	return EStateTreeRunStatus::Running;
}

FGameplayAbilitySpecHandle FCombatForgeTaskTryUseAbility::SelectAbility(FInstanceDataType& InstanceData,
	FGameplayTag& OutAbilityTag) const
{
	struct FWeightedCandidate
	{
		FGameplayAbilitySpecHandle AbilityHandle;
		FGameplayTag AbilityTag;
		float EffectiveWeight = 0.0f;
	};

	OutAbilityTag = FGameplayTag::EmptyTag;
	UAbilitySystemComponent* AbilitySystemComponent = InstanceData.Character->GetAbilitySystemComponent();
	const TArray<UObject*> ChooserResults = UChooserFunctionLibrary::EvaluateChooserMulti(
		InstanceData.EnemyState,
		InstanceData.AbilityChooser,
		UClass::StaticClass());

	TArray<FWeightedCandidate> Candidates;
	float TotalWeight = 0.0f;

	for (UObject* ChooserResult : ChooserResults)
	{
		UClass* AbilityClass = Cast<UClass>(ChooserResult);
		if (AbilityClass == nullptr
			|| !AbilityClass->IsChildOf(UCombatForgeGameplayAbility::StaticClass()))
		{
			continue;
		}

		FGameplayAbilitySpec* AbilitySpec = AbilitySystemComponent->FindAbilitySpecFromClass(AbilityClass);
		if (AbilitySpec == nullptr)
		{
			continue;
		}

		// Read everything needed off the spec now: CanActivateAbility below can grant or clear
		// abilities, which reallocates ActivatableAbilities and invalidates AbilitySpec.
		const FGameplayAbilitySpecHandle AbilityHandle = AbilitySpec->Handle;
		UGameplayAbility* Ability = AbilitySpec->GetPrimaryInstance();
		if (Ability == nullptr)
		{
			Ability = AbilitySpec->Ability;
		}

		UCombatForgeGameplayAbility* CombatForgeAbility = Cast<UCombatForgeGameplayAbility>(Ability);
		if (CombatForgeAbility == nullptr
			|| CombatForgeAbility->Weight <= 0.0f
			|| !CombatForgeAbility->CanActivateAbility(
				AbilityHandle,
				AbilitySystemComponent->AbilityActorInfo.Get()))
		{
			continue;
		}

		const FGameplayTag AbilityTag = CombatForgeAbility->GetPrimaryAbilityTag();
		const float EffectiveWeight = InstanceData.EnemyState->AbilitySelectionContext.GetEffectiveWeight(
			CombatForgeAbility->Weight,
			AbilityTag);
		if (EffectiveWeight <= 0.0f)
		{
			continue;
		}

		FWeightedCandidate& Candidate = Candidates.AddDefaulted_GetRef();
		Candidate.AbilityHandle = AbilityHandle;
		Candidate.AbilityTag = AbilityTag;
		Candidate.EffectiveWeight = EffectiveWeight;
		TotalWeight += EffectiveWeight;
	}

	if (Candidates.IsEmpty() || TotalWeight <= 0.0f)
	{
		return FGameplayAbilitySpecHandle();
	}

	const float SelectionValue = FMath::FRandRange(0.0f, TotalWeight);
	float CumulativeWeight = 0.0f;
	for (const FWeightedCandidate& Candidate : Candidates)
	{
		CumulativeWeight += Candidate.EffectiveWeight;
		if (SelectionValue <= CumulativeWeight)
		{
			OutAbilityTag = Candidate.AbilityTag;
			return Candidate.AbilityHandle;
		}
	}

	const FWeightedCandidate& LastCandidate = Candidates.Last();
	OutAbilityTag = LastCandidate.AbilityTag;
	return LastCandidate.AbilityHandle;
}

void FCombatForgeTaskTryUseAbility::RecordCommittedAbility(FInstanceDataType& InstanceData,
	const FGameplayTag AbilityTag) const
{
	InstanceData.EnemyState->AbilitySelectionContext.RecordAbilityUse(AbilityTag);

	if (AbilityCommittedEvent.IsValid())
	{
		InstanceData.Character->SendEvent(AbilityCommittedEvent);
	}
}
