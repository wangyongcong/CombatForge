// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeLibrary.h"

#include "Ability/CombatForgeAttributeSet.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "GameplayEffect.h"
#include "Interface/CombatForgeHitReceiverInterface.h"
#include "TimeDilation/CombatForgeTimeDilationComponent.h"
#include "TimeDilation/CombatForgeTimeDilationSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeLibrary)

FCombatForgeHitProcessResult UCombatForgeLibrary::ProcessHit(AActor* SourceActor, AActor* HitActor,
	const FHitResult& HitResult, const FCombatForgeHitSpec& HitSpec)
{
	UE_LOG(LogCombatForge, Verbose, TEXT("HIT: %s -> %s"), *GetNameSafe(SourceActor), *GetNameSafe(HitActor));
	FCombatForgeHitProcessResult Result;
	if (SourceActor == nullptr || HitActor == nullptr)
	{
		return Result;
	}

	FCombatForgeHitEventPayload HitPayload;
	HitPayload.SourceActor = SourceActor;
	HitPayload.HitData.HitLocation = HitResult.ImpactPoint;
	HitPayload.HitData.HitNormal = HitResult.ImpactNormal;
	HitPayload.HitData.HitBoneName = HitResult.BoneName;
	HitPayload.HitData.HitTag = HitSpec.HitTag;
	HitPayload.HitData.KnockbackMode = HitSpec.KnockbackMode;
	HitPayload.HitData.KnockbackStrength = HitSpec.KnockbackStrength;
	HitPayload.HitData.KnockUpStrength = HitSpec.KnockUpStrength;
	HitPayload.Damage = HitSpec.Damage;
	HitPayload.TraceDamageMultiplier = HitSpec.TraceDamageMultiplier;
	HitPayload.NormalizedCharge = HitSpec.NormalizedCharge;
	HitPayload.HitModifierTags = HitSpec.HitModifierTags;
	HitPayload.bFirstHitPerTargetInActivation = HitSpec.bFirstHitPerTargetInActivation;
	HitPayload.bBypassHyperArmor = HitSpec.bBypassHyperArmor;

	const bool bHitReceiver = HitActor->GetClass()->ImplementsInterface(UCombatForgeHitReceiverInterface::StaticClass());
	if (bHitReceiver)
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("HIT: BeforeHit %s -> %s"), *GetNameSafe(SourceActor), *GetNameSafe(HitActor));
		if (ICombatForgeHitReceiverInterface::Execute_OnBeforeHit(HitActor, HitPayload) == ECombatForgeHitHandleResult::Consume)
		{
			Result.bProcessed = true;
			Result.bConsumedByHitHandler = true;
			Result.HitPayload = HitPayload;
			return Result;
		}
	}

	UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(SourceActor);
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
	UAbilitySystemComponent* EffectSourceASC = SourceASC != nullptr ? SourceASC : TargetASC;
	FGameplayTag ShieldHitCueTag;
	if (EffectSourceASC != nullptr && TargetASC != nullptr)
	{
		const float HealthBeforeHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetHealthAttribute());
		const float ShieldBeforeHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetShieldAttribute());
		const float PostureBeforeHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute());
		const UCombatForgeAttributeSet* TargetAttributes = TargetASC->GetSet<UCombatForgeAttributeSet>();
		const uint64 DamageResolutionSequenceBeforeHit = TargetAttributes != nullptr
			? TargetAttributes->GetDamageResolutionSequence()
			: 0;
		const bool bAbsorbsSecondaryDamage = TargetASC->HasMatchingGameplayTag(
			GameplayEffect_Buff_Shield_AbsorbsSecondaryDamage);
		ShieldHitCueTag = ShieldBeforeHit > KINDA_SMALL_NUMBER
			? FindShieldHitCueTag(TargetASC)
			: FGameplayTag::EmptyTag;

		if (HitSpec.DamageEffectClass != nullptr)
		{
			FGameplayEffectContextHandle EffectContext = EffectSourceASC->MakeEffectContext();
			EffectContext.AddSourceObject(SourceActor);
			EffectContext.AddInstigator(SourceActor, SourceActor);

			FGameplayEffectSpecHandle SpecHandle =
				EffectSourceASC->MakeOutgoingSpec(HitSpec.DamageEffectClass, 1.0f, EffectContext);
			if (SpecHandle.IsValid())
			{
				if (HitSpec.DamageSetByCallerTag.IsValid())
				{
					SpecHandle.Data->SetSetByCallerMagnitude(HitSpec.DamageSetByCallerTag, HitSpec.Damage);
				}
				EffectSourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
		}

		float ShieldPassThroughFraction = 1.0f;
		if (bAbsorbsSecondaryDamage && TargetAttributes != nullptr
			&& TargetAttributes->GetDamageResolutionSequence() != DamageResolutionSequenceBeforeHit)
		{
			ShieldPassThroughFraction = CalculateShieldPassThroughFraction(
				TargetAttributes->GetLastResolvedIncomingDamage(),
				TargetAttributes->GetLastResolvedShieldDamage());
		}

		if (HitSpec.PostureDamageEffectClass != nullptr && HitSpec.PostureDamage > 0.0f)
		{
			const float CurrentPosture = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute());
			if (CurrentPosture > 0.0f)
			{
				const float Reduction = FMath::Clamp(TargetASC->GetNumericAttribute(
					UCombatForgeAttributeSet::GetPostureDamageReductionAttribute()), 0.0f, 1.0f);
				const float EffectivePostureDamage = HitSpec.PostureDamage
					* (1.0f - Reduction) * ShieldPassThroughFraction;
				if (EffectivePostureDamage > 0.0f)
				{
					FGameplayEffectContextHandle EffectContext = EffectSourceASC->MakeEffectContext();
					EffectContext.AddSourceObject(SourceActor);
					EffectContext.AddInstigator(SourceActor, SourceActor);

					FGameplayEffectSpecHandle SpecHandle = EffectSourceASC->MakeOutgoingSpec(
						HitSpec.PostureDamageEffectClass, 1.0f, EffectContext);
					if (SpecHandle.IsValid())
					{
						if (HitSpec.PostureDamageSetByCallerTag.IsValid())
						{
							SpecHandle.Data->SetSetByCallerMagnitude(
								HitSpec.PostureDamageSetByCallerTag, -EffectivePostureDamage);
						}
						EffectSourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
					}
				}
			}
		}

		ApplyExtraEffects(EffectSourceASC, TargetASC, SourceActor, HitSpec);

		const float HealthAfterHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetHealthAttribute());
		const float ShieldAfterHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetShieldAttribute());
		const float PostureAfterHit = TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute());
		Result.AppliedHealthDamage = FMath::Max(0.0f, HealthBeforeHit - HealthAfterHit);
		Result.AppliedShieldDamage = FMath::Max(0.0f, ShieldBeforeHit - ShieldAfterHit);
		Result.AppliedPostureDamage = FMath::Max(0.0f, PostureBeforeHit - PostureAfterHit);
		Result.AppliedDamage = Result.AppliedHealthDamage + Result.AppliedShieldDamage;
		HitPayload.Posture = PostureAfterHit;
		Result.TargetPosture = PostureAfterHit;
		Result.bProcessed = true;
	}

	// A receiver-only actor can still represent a valid authored impact even when it has no ASC.
	if (bHitReceiver)
	{
		Result.bProcessed = true;
	}

	if (ShieldHitCueTag.IsValid() && Result.AppliedShieldDamage > KINDA_SMALL_NUMBER)
	{
		ExecuteShieldHitCue(TargetASC, ShieldHitCueTag, SourceActor, HitActor, HitPayload,
			Result.AppliedShieldDamage);
	}

	ExecuteImpactCue(SourceASC, TargetASC, SourceActor, HitActor, HitPayload, HitSpec);
	if (ShouldApplyImpactTimeDilation(Result, HitSpec))
	{
		ApplyImpactTimeDilation(SourceActor, HitActor, HitSpec);
	}
	if (HitSpec.UsesImpactVisuals() && Result.bProcessed && !Result.bConsumedByHitHandler)
	{
		ApplyImpactVisuals(SourceActor, HitActor, HitSpec);
	}

	if (bHitReceiver)
	{
		ICombatForgeHitReceiverInterface::Execute_OnAfterHit(HitActor, HitPayload);
	}

	Result.HitPayload = HitPayload;
	return Result;
}

float UCombatForgeLibrary::CalculateShieldPassThroughFraction(
	const float ResolvedIncomingDamage, const float ResolvedShieldDamage)
{
	if (ResolvedIncomingDamage <= KINDA_SMALL_NUMBER)
	{
		return 1.0f;
	}

	return FMath::Clamp(
		(ResolvedIncomingDamage - ResolvedShieldDamage) / ResolvedIncomingDamage,
		0.0f, 1.0f);
}

bool UCombatForgeLibrary::ShouldApplyImpactTimeDilation(
	const FCombatForgeHitProcessResult& Result, const FCombatForgeHitSpec& HitSpec)
{
	if (!HitSpec.bUseImpactTimeDilation || !Result.bProcessed || Result.bConsumedByHitHandler)
	{
		return false;
	}

	switch (HitSpec.ImpactTimeDilationTrigger)
	{
	case ECombatForgeHitStopTrigger::ConfirmedHit:
		return true;

	case ECombatForgeHitStopTrigger::DamageOrPosture:
		return Result.AppliedDamage > KINDA_SMALL_NUMBER
			|| Result.AppliedPostureDamage > KINDA_SMALL_NUMBER;

	case ECombatForgeHitStopTrigger::HealthDamage:
		return Result.AppliedHealthDamage > KINDA_SMALL_NUMBER;

	default:
		return false;
	}
}

void UCombatForgeLibrary::ApplyExtraEffects(UAbilitySystemComponent* SourceASC,
	UAbilitySystemComponent* TargetASC, AActor* SourceActor, const FCombatForgeHitSpec& HitSpec)
{
	if (HitSpec.ExtraEffectClasses.IsEmpty())
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
	EffectContext.AddSourceObject(SourceActor);

	for (const TSubclassOf<UGameplayEffect>& ExtraEffectClass : HitSpec.ExtraEffectClasses)
	{
		if (ExtraEffectClass == nullptr)
		{
			continue;
		}

		FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(ExtraEffectClass, 1.0f, EffectContext);
		if (SpecHandle.IsValid())
		{
			SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	}
}

void UCombatForgeLibrary::ExecuteImpactCue(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
	AActor* SourceActor, AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload,
	const FCombatForgeHitSpec& HitSpec)
{
	UAbilitySystemComponent* CueASC = SourceASC != nullptr ? SourceASC : TargetASC;
	if (CueASC == nullptr || !HitSpec.ImpactCueTag.IsValid())
	{
		return;
	}

	FGameplayCueParameters CueParameters;
	CueParameters.Location = HitPayload.HitData.HitLocation;
	CueParameters.Normal = HitPayload.HitData.HitNormal;
	CueParameters.RawMagnitude = HitPayload.Damage;
	CueParameters.NormalizedMagnitude = HitPayload.Damage;
	CueParameters.Instigator = SourceActor;
	CueParameters.EffectCauser = SourceActor;
	CueParameters.SourceObject = HitActor;
	CueParameters.AggregatedSourceTags.AddTag(HitPayload.HitData.HitTag);

	CueASC->ExecuteGameplayCue(HitSpec.ImpactCueTag, CueParameters);
}

FGameplayTag UCombatForgeLibrary::FindShieldHitCueTag(const UAbilitySystemComponent* TargetASC)
{
	if (TargetASC == nullptr)
	{
		return FGameplayTag::EmptyTag;
	}

	const FGameplayTagContainer ShieldTags(GameplayEffect_Buff_Shield);
	const TArray<FActiveGameplayEffectHandle> ShieldEffectHandles = TargetASC->GetActiveEffects(
		FGameplayEffectQuery::MakeQuery_MatchAllOwningTags(ShieldTags));
	for (const FActiveGameplayEffectHandle& Handle : ShieldEffectHandles)
	{
		const FActiveGameplayEffect* ActiveEffect = TargetASC->GetActiveGameplayEffect(Handle);
		if (ActiveEffect == nullptr || ActiveEffect->Spec.Def == nullptr)
		{
			continue;
		}

		for (const FGameplayEffectCue& ShieldCue : ActiveEffect->Spec.Def->GameplayCues)
		{
			for (const FGameplayTag& CueTag : ShieldCue.GameplayCueTags)
			{
				const FGameplayTag HitCueTag = FGameplayTag::RequestGameplayTag(
					FName(CueTag.ToString() + TEXT(".Hit")), false);
				if (HitCueTag.IsValid())
				{
					return HitCueTag;
				}
			}
		}
	}

	return FGameplayTag::EmptyTag;
}

void UCombatForgeLibrary::ExecuteShieldHitCue(UAbilitySystemComponent* TargetASC,
	const FGameplayTag& ShieldHitCueTag, AActor* SourceActor, AActor* HitActor,
	const FCombatForgeHitEventPayload& HitPayload, const float AppliedShieldDamage)
{
	if (TargetASC == nullptr || !ShieldHitCueTag.IsValid())
	{
		return;
	}

	FGameplayCueParameters CueParameters;
	CueParameters.Location = HitPayload.HitData.HitLocation;
	CueParameters.Normal = HitPayload.HitData.HitNormal;
	CueParameters.RawMagnitude = AppliedShieldDamage;
	CueParameters.NormalizedMagnitude = AppliedShieldDamage;
	CueParameters.Instigator = SourceActor;
	CueParameters.EffectCauser = SourceActor;
	CueParameters.SourceObject = HitActor;
	CueParameters.AggregatedSourceTags.AddTag(HitPayload.HitData.HitTag);

	TargetASC->ExecuteGameplayCue(ShieldHitCueTag, CueParameters);
}

void UCombatForgeLibrary::ApplyImpactTimeDilation(AActor* SourceActor, AActor* HitActor,
	const FCombatForgeHitSpec& HitSpec)
{
	auto RequestActorTimeDilation = [&HitSpec](AActor* Actor)
	{
		if (Actor != nullptr)
		{
			if (UCombatForgeTimeDilationComponent* TimeDilationComponent =
				Actor->FindComponentByClass<UCombatForgeTimeDilationComponent>())
			{
				TimeDilationComponent->RequestActorTimeDilation(HitSpec.ImpactTimeDilation);
			}
		}
	};

	switch (HitSpec.ImpactTimeDilationScope)
	{
	case ECombatForgeHitStopScope::Participants:
		RequestActorTimeDilation(SourceActor);
		if (HitActor != SourceActor)
		{
			RequestActorTimeDilation(HitActor);
		}
		break;

	case ECombatForgeHitStopScope::SourceOnly:
		RequestActorTimeDilation(SourceActor);
		break;

	case ECombatForgeHitStopScope::TargetOnly:
		RequestActorTimeDilation(HitActor);
		break;

	case ECombatForgeHitStopScope::Global:
		if (UWorld* World = SourceActor != nullptr ? SourceActor->GetWorld()
			: (HitActor != nullptr ? HitActor->GetWorld() : nullptr))
		{
			if (UCombatForgeTimeDilationSubsystem* TimeDilationSubsystem =
				World->GetSubsystem<UCombatForgeTimeDilationSubsystem>())
			{
				TimeDilationSubsystem->RequestGlobalTimeDilation(HitSpec.ImpactTimeDilation);
			}
		}
		break;
	}
}

void UCombatForgeLibrary::AddImpactVisuals(FCombatForgeHitSpec& HitSpec, const FCombatForgeImpactVisuals& Visuals)
{
	if (Visuals.bUseTargetShake)
	{
		HitSpec.bUseImpactVisualShake = true;
		HitSpec.ImpactVisualShake = Visuals.TargetShake;
	}
	if (Visuals.bUseOwnerShake)
	{
		HitSpec.bUseAttackerVisualShake = true;
		HitSpec.AttackerVisualShake = Visuals.OwnerShake;
	}
	if (Visuals.bUseFreeze)
	{
		HitSpec.bUseImpactVisualFreeze = true;
		HitSpec.ImpactVisualFreeze = Visuals.Freeze;
	}
}

void UCombatForgeLibrary::ApplyImpactVisuals(AActor* SourceActor, AActor* HitActor,
	const FCombatForgeHitSpec& HitSpec)
{
	UCombatForgeTimeDilationComponent* SourceTimeDilation = SourceActor != nullptr
		? SourceActor->FindComponentByClass<UCombatForgeTimeDilationComponent>()
		: nullptr;
	UCombatForgeTimeDilationComponent* TargetTimeDilation = HitActor != nullptr
		? HitActor->FindComponentByClass<UCombatForgeTimeDilationComponent>()
		: nullptr;

	auto RequestShake = [](UCombatForgeTimeDilationComponent* TimeDilationComponent,
		const FCombatForgeVisualShakeRequest& Request)
	{
		if (TimeDilationComponent != nullptr)
		{
			TimeDilationComponent->RequestVisualHitStopShake(
				FMath::Max(Request.Amplitude, 0.0f),
				FMath::Max(Request.Frequency, 0.0f),
				FMath::Max(Request.Duration, 0.0f),
				Request.Priority);
		}
	};

	if (HitSpec.bUseImpactVisualShake)
	{
		RequestShake(TargetTimeDilation, HitSpec.ImpactVisualShake);
	}
	if (HitSpec.bUseAttackerVisualShake)
	{
		RequestShake(SourceTimeDilation, HitSpec.AttackerVisualShake);
	}
	if (HitSpec.bUseImpactVisualFreeze)
	{
		// Applied after the impact time dilation, so the slowdown resumes once the freeze ends.
		const float FreezeDuration = FMath::Max(HitSpec.ImpactVisualFreeze.Duration, 0.0f);
		for (UCombatForgeTimeDilationComponent* TimeDilationComponent : { SourceTimeDilation, TargetTimeDilation })
		{
			if (TimeDilationComponent != nullptr)
			{
				TimeDilationComponent->RequestVisualHitStopFreeze(FreezeDuration,
					HitSpec.ImpactVisualFreeze.Priority);
			}
		}
	}
}
