// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeGuardAbility.h"

#include "Ability/CombatForgeAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameplayEffect.h"
#include "Input/CombatForgeActionInput.h"
#include "TimerManager.h"
#include "TimeDilation/CombatForgeTimeDilationComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeGuardAbility)

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_GuardAbility, "CombatForge.Source.GuardAbility");

bool UCombatForgeGuardAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent =	ActorInfo != nullptr ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const ACombatForgeCharacter* Character = ActorInfo != nullptr
		? Cast<ACombatForgeCharacter>(ActorInfo->AvatarActor.Get())
		: nullptr;
	const UCombatForgeActionInput* ActionInput = Character != nullptr
		? Character->FindComponentByClass<UCombatForgeActionInput>()
		: nullptr;

	// Player input may leave the Guard branch selected while another action is finishing.
	// Do not let StateTree restart Guard after the physical button has already been released.
	if (ActionInput != nullptr
		&& !ActionInput->IsStartedTagActive(CombatForgeTags::CombatForge_Event_GuardStarted))
	{
		return false;
	}

	return AbilitySystemComponent != nullptr
		&& AbilitySystemComponent->HasAttributeSetForAttribute(UCombatForgeAttributeSet::GetStaminaAttribute())
		&& AbilitySystemComponent->GetNumericAttribute(UCombatForgeAttributeSet::GetStaminaAttribute()) > 0.0f;
}

void UCombatForgeGuardAbility::OnAbilityStarted(ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	bGuardBreakTriggered = false;
	Character->RegisterHitHandler(this);
	StartStaminaDrain();
}

void UCombatForgeGuardAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
	StopStaminaDrain();
	Character->UnregisterHitHandler(this);
	Super::OnAbilityEnding(Character, bWasCancelled);
}

ECombatForgeHitHandleResult UCombatForgeGuardAbility::OnHit_Implementation(const FCombatForgeHitEventPayload& HitPayload)
{
	ACombatForgeCharacter* Character = GetCharacter();
	if (const UCombatForgeActionInput* ActionInput = GetActionInput();
		ActionInput != nullptr
		&& !ActionInput->IsStartedTagActiveOrRecentlyReleased(CombatForgeTags::CombatForge_Event_GuardStarted, GuardReleaseGraceSeconds))
	{
		return ECombatForgeHitHandleResult::Continue;
	}

	if (!IsWithinGuardAngle(Character, HitPayload.SourceActor))
	{
		return ECombatForgeHitHandleResult::Continue;
	}
	if (bFaceAttackerOnGuard)
	{
		FaceAttacker(HitPayload);
	}

	ApplyStaminaCost(StaminaCost);
	HandleBlockResult();

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	const bool bGuardBroken = AbilitySystemComponent->GetNumericAttribute(UCombatForgeAttributeSet::GetStaminaAttribute()) <= 0.0f;
	const FGameplayTag ImpactCueTag = bGuardBroken ? GuardBreakImpactCueTag : GuardedImpactCueTag;
	const ECombatForgeKnockbackMode KnockbackMode = bGuardBroken ? GuardBreakKnockbackMode	: GuardedKnockbackMode;
	const float KnockbackStrength = bGuardBroken ? GuardBreakKnockbackStrength	: GuardedKnockbackStrength;
	const float KnockUpStrength = bGuardBroken	? GuardBreakKnockUpStrength	: GuardedKnockUpStrength;

	ExecuteImpactCue(ImpactCueTag, HitPayload);
	if (bGuardBroken)
	{
		if (bUseGuardBreakImpactTimeDilation)
		{
			ApplyImpactTimeDilation(GuardBreakImpactTimeDilation, HitPayload);
		}
	}
	else if (bUseGuardedImpactTimeDilation)
	{
		ApplyImpactTimeDilation(GuardedImpactTimeDilation, HitPayload);
	}
	ApplyKnockback(KnockbackMode, KnockbackStrength, KnockUpStrength, HitPayload);

	if (bGuardBroken)
	{
		StopStaminaDrain();
		if (!bGuardBreakTriggered)
		{
			bGuardBreakTriggered = true;
			const bool bKnockdownHit =	HitPayload.HitData.HitTag.GetTagName() == TEXT("HitReaction.Knockdown");
			if (bKnockdownHit)
			{
				Character->SetKnockdownSource(HitPayload.SourceActor);
			}
			Character->SendEvent(bKnockdownHit
					? CombatForgeTags::CombatForge_Event_Knockdown
					: CombatForgeTags::CombatForge_Event_GuardBreak,
				FConstStructView::Make(HitPayload),
				StaticClass()->GetFName());
		}
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
	else
	{
		Character->SendEvent(CombatForgeTags::CombatForge_Event_Guarded, FConstStructView::Make(HitPayload), StaticClass()->GetFName());
	}

	return ECombatForgeHitHandleResult::Consume;
}

void UCombatForgeGuardAbility::HandleBlockResult()
{
}

const UCombatForgeActionInput* UCombatForgeGuardAbility::GetActionInput() const
{
	const ACombatForgeCharacter* Character = GetCharacter();
	return Character != nullptr ? Character->FindComponentByClass<UCombatForgeActionInput>() : nullptr;
}

bool UCombatForgeGuardAbility::IsWithinGuardAngle(const ACombatForgeCharacter* Character, const AActor* SourceActor) const
{
	const FVector DirectionToSource = (SourceActor->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
	const FVector Forward = Character->GetActorForwardVector().GetSafeNormal2D();
	const float HalfAngleRadians = FMath::DegreesToRadians(FMath::Clamp(GuardAngleRange, 0.0f, 360.0f) * 0.5f);
	return FVector::DotProduct(Forward, DirectionToSource) >= FMath::Cos(HalfAngleRadians);
}

void UCombatForgeGuardAbility::StartStaminaDrain()
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent == nullptr || GetCharacter() == nullptr)
	{
		return;
	}

	if (AbilitySystemComponent->GetNumericAttribute(UCombatForgeAttributeSet::GetStaminaAttribute()) <= 0.0f)
	{
		return;
	}

	if (StaminaDrainPerSecond <= 0.0f || StaminaCostEffectClass == nullptr)
	{
		return;
	}

	const float Interval = FMath::Max(StaminaDrainInterval, 0.01f);
	GetCharacter()->GetWorldTimerManager().SetTimer(StaminaDrainTimerHandle, this,	&ThisClass::HandleStaminaDrainTick, Interval, true);
}

void UCombatForgeGuardAbility::StopStaminaDrain()
{
	if (ACombatForgeCharacter* Character = GetCharacter())
	{
		Character->GetWorldTimerManager().ClearTimer(StaminaDrainTimerHandle);
	}
}

void UCombatForgeGuardAbility::HandleStaminaDrainTick()
{
	if (const UCombatForgeActionInput* ActionInput = GetActionInput();
		ActionInput != nullptr
		&& !ActionInput->IsStartedTagActiveOrRecentlyReleased(CombatForgeTags::CombatForge_Event_GuardStarted, GuardReleaseGraceSeconds))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	const float Interval = FMath::Max(StaminaDrainInterval, 0.01f);
	ApplyStaminaCost(StaminaDrainPerSecond * Interval);

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent != nullptr && AbilitySystemComponent->GetNumericAttribute(UCombatForgeAttributeSet::GetStaminaAttribute()) <= 0.0f)
	{
		StopStaminaDrain();
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
}

void UCombatForgeGuardAbility::ApplyStaminaCost(const float Cost)
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent == nullptr || StaminaCostEffectClass == nullptr || Cost <= 0.0f)
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(StaminaCostEffectClass, GetAbilityLevel(), EffectContext);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	if (StaminaCostSetByCallerTag.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(StaminaCostSetByCallerTag, -Cost);
	}
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get(), GetCurrentActivationInfoRef().GetActivationPredictionKey());
}

void UCombatForgeGuardAbility::ExecuteImpactCue(FGameplayTag CueTag, const FCombatForgeHitEventPayload& HitPayload) const
{
	if (!CueTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	FGameplayCueParameters CueParameters;
	CueParameters.Location = HitPayload.HitData.HitLocation;
	CueParameters.Normal = HitPayload.HitData.HitNormal;
	CueParameters.Instigator = HitPayload.SourceActor;
	CueParameters.EffectCauser = HitPayload.SourceActor;
	CueParameters.SourceObject = this;
	CueParameters.AggregatedSourceTags.AddTag(HitPayload.HitData.HitTag);
	AbilitySystemComponent->ExecuteGameplayCue(CueTag, CueParameters);
}

void UCombatForgeGuardAbility::ApplyImpactTimeDilation(const FCombatForgeTimeDilationRequest& Request, const FCombatForgeHitEventPayload& HitPayload) const
{
	GetCharacter()->GetTimeDilationComponent()->RequestActorTimeDilation(Request);

	if (ACombatForgeCharacter* SourceCharacter = Cast<ACombatForgeCharacter>(HitPayload.SourceActor))
	{
		SourceCharacter->GetTimeDilationComponent()->RequestActorTimeDilation(Request);
	}
}

void UCombatForgeGuardAbility::ApplyKnockback(ECombatForgeKnockbackMode Mode, float Strength,
	float KnockUpStrength, const FCombatForgeHitEventPayload& HitPayload) const
{
	// Guard sources mode and strength from its own configuration rather than from the hit, so it
	// uses the explicit form rather than FCombatForgeKnockbackConfig.
	CombatForgeKnockback::Apply(*GetCharacter(), Mode, Strength, KnockUpStrength,
		HitPayload.HitData.HitNormal, HitPayload.SourceActor);
}

void UCombatForgeGuardAbility::FaceAttacker(const FCombatForgeHitEventPayload& HitPayload) const
{
	ACombatForgeCharacter* Character = GetCharacter();
	const FVector DirectionToSource =
		(HitPayload.SourceActor->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
	if (DirectionToSource.IsNearlyZero())
	{
		return;
	}

	FCombatForgeFacingRequest Request;
	Request.SourceTag = CombatForge_Source_GuardAbility;
	Request.TargetType = EFacingTargetType::ExplicitYaw;
	Request.TargetYaw = DirectionToSource.ToOrientationRotator().Yaw;
	Request.TurnMode = FaceAttackerTurnMode;
	Request.TurnSpeed = FaceAttackerTurnSpeed;
	Request.Priority = 0;
	Character->RequestFacing(Request);
}
