// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskPlayMontage.h"

#include "CombatForge.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Framework/CombatForgeCharacter.h"
#include "Common/CombatForgeGameplayTags.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskPlayMontage)

FCombatForgeTaskPlayMontage::FCombatForgeTaskPlayMontage()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;

	OnMontageEndedEvent = CombatForgeTags::CombatForge_Event_MontageEnded;
}

EStateTreeRunStatus FCombatForgeTaskPlayMontage::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	UAnimMontage* Montage = InstanceData.Montage.Get();
	if (Character == nullptr || Montage == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	USkeletalMeshComponent* MeshComponent = Character->GetMesh();
	UAnimInstance* AnimInstance = MeshComponent != nullptr ? MeshComponent->GetAnimInstance() : nullptr;
	if (AnimInstance == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	const float Duration = AnimInstance->Montage_Play(Montage, PlayRate);
	if (Duration <= 0.0f)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!StartSection.IsNone())
	{
		AnimInstance->Montage_JumpToSection(StartSection, Montage);
	}

	InstanceData.AnimInstance = AnimInstance;
	InstanceData.PlayingMontage = Montage;

	const TWeakObjectPtr<ACombatForgeCharacter> WeakCharacter(Character);
	const FGameplayTag EventTag = OnMontageEndedEvent;
	const FName EventOrigin(TEXT("PlayMontageTask"));

	FOnMontageEnded EndDelegate;
	EndDelegate.BindLambda([WeakCharacter, EventTag, EventOrigin](UAnimMontage* InMontage, bool bInterrupted)
	{
		ACombatForgeCharacter* TargetCharacter = WeakCharacter.Get();
		if (TargetCharacter == nullptr || !EventTag.IsValid())
		{
			return;
		}

		FCombatForgeMontageEndPayload Payload;
		Payload.Reason = bInterrupted ? ECombatForgeMontageEndReason::Interrupted : ECombatForgeMontageEndReason::Ended;
		TargetCharacter->SendEvent(EventTag, FConstStructView::Make(Payload), EventOrigin);
	});
	// NOTICE: It's not triggered at the end of the montage if bEnableAutoBlendOut is false.
	AnimInstance->Montage_SetEndDelegate(EndDelegate, Montage);

	FOnMontageBlendingOutStarted BlendOutDelegate;
	BlendOutDelegate.BindLambda([WeakCharacter, EventTag, EventOrigin](UAnimMontage* InMontage, bool bInterrupted)
	{
		ACombatForgeCharacter* TargetCharacter = WeakCharacter.Get();
		if (TargetCharacter == nullptr || !EventTag.IsValid())
		{
			return;
		}

		FCombatForgeMontageEndPayload Payload;
		Payload.Reason = ECombatForgeMontageEndReason::BlendOut;
		TargetCharacter->SendEvent(EventTag, FConstStructView::Make(Payload), EventOrigin);
	});
	AnimInstance->Montage_SetBlendingOutDelegate(BlendOutDelegate, Montage);

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskPlayMontage::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	if (!bEndTaskOnMontageEnded)
	{
		return EStateTreeRunStatus::Running;
	}

	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* PlayingMontage = InstanceData.PlayingMontage.Get();
	if (AnimInstance == nullptr || PlayingMontage == nullptr)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	// Montage_IsPlaying return false if the montage reaches end but doesn't blend out (bEnableAutoBlendOut is false)
	return AnimInstance->Montage_IsPlaying(PlayingMontage)
		? EStateTreeRunStatus::Running
		: EStateTreeRunStatus::Succeeded;
}

void FCombatForgeTaskPlayMontage::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UAnimInstance* AnimInstance = InstanceData.AnimInstance.Get();
	UAnimMontage* PlayingMontage = InstanceData.PlayingMontage.Get();

	if (AnimInstance != nullptr && PlayingMontage != nullptr)
	{
		FOnMontageEnded EmptyEndDelegate;
		AnimInstance->Montage_SetEndDelegate(EmptyEndDelegate, PlayingMontage);

		FOnMontageBlendingOutStarted EmptyBlendDelegate;
		AnimInstance->Montage_SetBlendingOutDelegate(EmptyBlendDelegate, PlayingMontage);

		const bool bMontagePlaying = AnimInstance->Montage_IsPlaying(PlayingMontage);
		const bool bMontageActive = AnimInstance->Montage_IsActive(PlayingMontage);
		if (bMontagePlaying || bMontageActive)
		{
			AnimInstance->Montage_Stop(ExitBlendOutTime, PlayingMontage);
		}
	}

	InstanceData.AnimInstance = nullptr;
	InstanceData.PlayingMontage = nullptr;

	FCombatForgeTaskBase::ExitState(Context, Transition);
}
