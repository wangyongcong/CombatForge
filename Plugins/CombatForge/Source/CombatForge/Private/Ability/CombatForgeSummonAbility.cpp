// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeSummonAbility.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/StateTreeComponent.h"
#include "Engine/World.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeSummonedEntityInterface.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSummonAbility)

bool UCombatForgeSummonAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(ActorInfo->AvatarActor.Get());
	return Character != nullptr
		&& !Spawners.IsEmpty();
}

void UCombatForgeSummonAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);

	bSummonPointReached = false;
	bFinishingSummon = false;
	bHoldActive = false;
	bHoldCompleted = false;
	bEndActionApplied = false;
	bEndingMontageAfterHold = false;
	SpawnedSummons.Reset();

	if (SummonMontage == nullptr)
	{
		SummonActors();
		if (HoldTime > 0.0f)
		{
			BeginSummonHold();
		}
		else
		{
			FinishSummonMontage();
		}
		return;
	}

	SummonAnimInstance = Character->GetMesh() != nullptr ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (SummonAnimInstance == nullptr)
	{
		EndSummonAbility(true);
		return;
	}

	WaitForSpawnEvent(SummonGameplayEventTag);

	if (SummonAnimInstance->Montage_Play(SummonMontage) <= 0.0f)
	{
		EndSummonAbility(true);
		return;
	}

	ActiveSummonMontage = SummonMontage;
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::HandleSummonMontageEnded);
	SummonAnimInstance->Montage_SetEndDelegate(EndDelegate, ActiveSummonMontage);

	if (HoldTime > 0.0f && !SummonGameplayEventTag.IsValid())
	{
		SummonActors();
		BeginSummonHold();
	}
}

void UCombatForgeSummonAbility::OnSummonActor_Implementation(AActor* SummonedActor)
{
	(void)SummonedActor;
}

void UCombatForgeSummonAbility::OnSummonFinished_Implementation()
{
}

void UCombatForgeSummonAbility::EndSummonAbility(bool bWasCancelled)
{
	if (!bFinishingSummon)
	{
		bFinishingSummon = true;
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bWasCancelled);
	}
}

void UCombatForgeSummonAbility::HandleSpawnGameplayEvent(FGameplayEventData Payload)
{
	(void)Payload;

	if (bSummonOnEveryEvent)
	{
		bSummonPointReached = false;
	}

	SummonActors();
	if (HoldTime > 0.0f)
	{
		BeginSummonHold();
	}
}

void UCombatForgeSummonAbility::HandleSummonMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != ActiveSummonMontage)
	{
		return;
	}

	ClearSummonMontageDelegate();
	ActiveSummonMontage = nullptr;
	if (bEndingMontageAfterHold)
	{
		EndSummonAbility(false);
		return;
	}

	if (bInterrupted && !bEndingMontageAfterHold)
	{
		EndSummonAbility(true);
		return;
	}

	if (HoldTime > 0.0f && !bHoldCompleted)
	{
		EndSummonAbility(true);
		return;
	}

	if (!SummonGameplayEventTag.IsValid() && !bSummonPointReached)
	{
		SummonActors();
	}

	FinishSummonMontage();
}

void UCombatForgeSummonAbility::HandleHoldTimeElapsed()
{
	CompleteSummonHold();
}

void UCombatForgeSummonAbility::SummonActors()
{
	if (bSummonPointReached)
	{
		return;
	}

	ACombatForgeCharacter* Character = GetCharacter();
	if (Character == nullptr || GetWorld() == nullptr)
	{
		EndSummonAbility(true);
		return;
	}

	bSummonPointReached = true;
	StartSpawners();
}

void UCombatForgeSummonAbility::HandleSpawnedActor(AActor* SpawnedActor)
{
	SpawnedSummons.Add(SpawnedActor);
	Super::HandleSpawnedActor(SpawnedActor);
	if (IsActive() && IsValid(SpawnedActor))
	{
		OnSummonActor(SpawnedActor);
	}
}

void UCombatForgeSummonAbility::BeginSummonHold()
{
	if (!IsActive() || bHoldActive || bHoldCompleted)
	{
		return;
	}

	if (HoldTime <= 0.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		EndSummonAbility(true);
		return;
	}

	bHoldActive = true;
	World->GetTimerManager().SetTimer(HoldTimerHandle, this, &ThisClass::HandleHoldTimeElapsed, HoldTime, false);
}

void UCombatForgeSummonAbility::CompleteSummonHold()
{
	if (!bHoldActive || bHoldCompleted)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HoldTimerHandle);
	}

	bHoldActive = false;
	bHoldCompleted = true;
	StopSpawners(false);
	ApplySummonEndAction();
	OnSummonFinished();

	if (SummonAnimInstance != nullptr && ActiveSummonMontage != nullptr)
	{
		bEndingMontageAfterHold = true;
		if (!EndMontageSectionName.IsNone() && ActiveSummonMontage->IsValidSectionName(EndMontageSectionName))
		{
			SummonAnimInstance->Montage_JumpToSection(EndMontageSectionName, ActiveSummonMontage);
		}
		else
		{
			SummonAnimInstance->Montage_Stop(0.0f, ActiveSummonMontage);
		}
		return;
	}

	EndSummonAbility(false);
}

void UCombatForgeSummonAbility::FinishSummonMontage()
{
	if (!IsActive())
	{
		return;
	}

	OnSummonFinished();
	if (bEndAbilityAfterSummonMontage)
	{
		EndSummonAbility(false);
	}
}

void UCombatForgeSummonAbility::OnSpawningEnded()
{
	bFinishingSummon = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HoldTimerHandle);
	}

	ClearSummonMontageDelegate();
	if (SummonAnimInstance != nullptr && ActiveSummonMontage != nullptr)
	{
		const bool bMontagePlaying = SummonAnimInstance->Montage_IsPlaying(ActiveSummonMontage);
		const bool bMontageActive = SummonAnimInstance->Montage_IsActive(ActiveSummonMontage);
		if (bMontagePlaying || bMontageActive)
		{
			SummonAnimInstance->Montage_Stop(0.0f, ActiveSummonMontage);
		}
	}

	ApplySummonEndAction();
	SpawnedSummons.Reset();
	SummonAnimInstance = nullptr;
	ActiveSummonMontage = nullptr;
	bSummonPointReached = false;
	bHoldActive = false;
	bHoldCompleted = false;
	bEndingMontageAfterHold = false;
}

void UCombatForgeSummonAbility::ApplySummonEndAction()
{
	if (bEndActionApplied)
	{
		return;
	}

	bEndActionApplied = true;
	if (EndAction == ECombatForgeSummonEndAction::Destroy)
	{
		for (TObjectPtr<AActor>& SpawnedSummon : SpawnedSummons)
		{
			if (SpawnedSummon != nullptr)
			{
				SpawnedSummon->Destroy();
			}
		}
	}
	else if (EndAction == ECombatForgeSummonEndAction::SendStateTreeEvent && EndStateTreeEventTag.IsValid())
	{
		const FName EventOrigin = GetClass()->GetFName();
		for (TObjectPtr<AActor>& SpawnedSummon : SpawnedSummons)
		{
			if (ACombatForgeCharacter* SummonedCharacter = Cast<ACombatForgeCharacter>(SpawnedSummon))
			{
				SummonedCharacter->SendEvent(EndStateTreeEventTag, FConstStructView(), EventOrigin);
			}
		}
	}
	else
	{
		for (TObjectPtr<AActor>& SpawnedSummon : SpawnedSummons)
		{
			if (SpawnedSummon != nullptr && SpawnedSummon->GetClass()->ImplementsInterface(UCombatForgeSummonedEntityInterface::StaticClass()))
			{
				ICombatForgeSummonedEntityInterface::Execute_OnSummonEnded(SpawnedSummon);
			}
		}
	}
}

void UCombatForgeSummonAbility::ClearSummonMontageDelegate()
{
	if (SummonAnimInstance != nullptr && ActiveSummonMontage != nullptr)
	{
		FOnMontageEnded EmptyEndDelegate;
		SummonAnimInstance->Montage_SetEndDelegate(EmptyEndDelegate, ActiveSummonMontage);
	}
}
