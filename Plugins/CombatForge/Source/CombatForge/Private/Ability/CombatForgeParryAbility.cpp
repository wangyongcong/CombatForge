// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeParryAbility.h"

#include "Ability/CombatForgeAttributeSet.h"
#include "Ability/CombatForgeLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameplayEffect.h"
#include "TimeDilation/CombatForgeTimeDilationComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeParryAbility)

UCombatForgeParryAbility::UCombatForgeParryAbility(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ParryImpactTimeDilation.TimeScale = 0.001f;
	ParryImpactTimeDilation.Duration = 0.12f;
	ParryImpactTimeDilation.Priority = 20;

	ParryBreakImpactTimeDilation.TimeScale = 0.001f;
	ParryBreakImpactTimeDilation.Duration = 0.16f;
	ParryBreakImpactTimeDilation.Priority = 30;
}

void UCombatForgeParryAbility::OnAbilityStarted(
	ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	Character->RegisterHitHandler(this);
}

void UCombatForgeParryAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
	Character->UnregisterHitHandler(this);
	Super::OnAbilityEnding(Character, bWasCancelled);
}

ECombatForgeHitHandleResult UCombatForgeParryAbility::OnHit_Implementation(const FCombatForgeHitEventPayload& HitPayload)
{
	ACombatForgeCharacter* SourceCharacter = Cast<ACombatForgeCharacter>(HitPayload.SourceActor);
	if (SourceCharacter == nullptr || !CanParryHit(HitPayload, *SourceCharacter))
	{
		return ECombatForgeHitHandleResult::Continue;
	}

	ACombatForgeCharacter* Character = GetCharacter();
	const UCombatForgeCharacterState* SourceState = SourceCharacter->GetSharedCharacterState();

	UAbilitySystemComponent* DefenderASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* AttackerASC = SourceCharacter->GetAbilitySystemComponent();
	const float CurrentPosture = AttackerASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute());
	const float PostureDamageReduction = FMath::Clamp(AttackerASC->GetNumericAttribute(
		UCombatForgeAttributeSet::GetPostureDamageReductionAttribute()), 0.0f, 1.0f);
	const float AppliedPostureDamage = SourceState->HasStateTag(CombatForgeTags::CombatForge_State_PerfectParryWindow)
		? CurrentPosture
		: PostureDamage * (1.0f - PostureDamageReduction);
	if (PostureDamageEffectClass != nullptr && AppliedPostureDamage > 0.0f)
	{
		FGameplayEffectContextHandle EffectContext = DefenderASC->MakeEffectContext();
		EffectContext.AddSourceObject(this);
		EffectContext.AddInstigator(Character, Character);

		FGameplayEffectSpecHandle SpecHandle = DefenderASC->MakeOutgoingSpec(
			PostureDamageEffectClass, GetAbilityLevel(), EffectContext);
		if (SpecHandle.IsValid())
		{
			if (DamageSetByCallerTag.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(DamageSetByCallerTag, -AppliedPostureDamage);
			}
			DefenderASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), AttackerASC);
		}
	}

	const float NewPosture = AttackerASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute());
	const bool IsPostureBroken = NewPosture <= 0.0f;
	ApplyParryImpact(IsPostureBroken, SourceCharacter);

	FCombatForgeParryEventPayload ParryPayload;
	ParryPayload.AttackType = HitPayload.HitData.HitTag;
	SourceCharacter->SendEvent(
		IsPostureBroken
			? CombatForgeTags::CombatForge_Event_PostureBroken
			: CombatForgeTags::CombatForge_Event_Parried,
		FConstStructView::Make(ParryPayload),
		StaticClass()->GetFName());

	OnParry(IsPostureBroken, HitPayload.HitData.HitLocation, HitPayload.HitData.HitNormal);

	return ECombatForgeHitHandleResult::Consume;
}

bool UCombatForgeParryAbility::CanParryHit(const FCombatForgeHitEventPayload& HitPayload,
	const ACombatForgeCharacter& SourceCharacter) const
{
	const ACombatForgeCharacter* Character = GetCharacter();
	if (Character == nullptr
		|| !HitPayload.HitData.HitTag.MatchesTag(CombatForgeTags::CombatForge_Trace_Parryable))
	{
		return false;
	}

	if (!Character->GetSharedCharacterState()->HasStateTag(CombatForgeTags::CombatForge_State_ParryWindow)
		|| !SourceCharacter.GetSharedCharacterState()->HasStateTag(CombatForgeTags::CombatForge_State_ParryWindow))
	{
		return false;
	}

	const FVector DirectionToSource =
		(SourceCharacter.GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
	const FVector Forward = Character->GetActorForwardVector().GetSafeNormal2D();
	const float HalfAngle = FMath::Clamp(ParryAcceptanceAngle, 0.0f, 360.0f) * 0.5f;
	const float MinForwardDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));
	return !DirectionToSource.IsNearlyZero() && FVector::DotProduct(Forward, DirectionToSource) >= MinForwardDot;
}

void UCombatForgeParryAbility::ApplyParryImpact(bool bIsPostureBroken,
	ACombatForgeCharacter* SourceCharacter) const
{
	ApplyParryHitStop(bIsPostureBroken, SourceCharacter);
	ApplyParryImpactVisuals(bIsPostureBroken, SourceCharacter);
}

void UCombatForgeParryAbility::ApplyParryHitStop(bool bIsPostureBroken,
	ACombatForgeCharacter* SourceCharacter) const
{
	const bool bUseBreakTimeDilation = bIsPostureBroken && bUseParryBreakImpactTimeDilation;
	if (!bUseBreakTimeDilation && !bUseParryImpactTimeDilation)
	{
		return;
	}

	ApplyImpactTimeDilation(bUseBreakTimeDilation
		? ParryBreakImpactTimeDilation
		: ParryImpactTimeDilation, SourceCharacter);
}

void UCombatForgeParryAbility::ApplyParryImpactVisuals(bool bIsPostureBroken,
	ACombatForgeCharacter* SourceCharacter) const
{
	const FCombatForgeImpactVisuals& Visuals = bIsPostureBroken && bUseParryBreakImpactVisuals
		? ParryBreakImpactVisuals
		: ParryImpactVisuals;
	if (!Visuals.IsEnabled())
	{
		return;
	}

	FCombatForgeHitSpec VisualsOnlySpec;
	UCombatForgeLibrary::AddImpactVisuals(VisualsOnlySpec, Visuals);
	UCombatForgeLibrary::ApplyImpactVisuals(GetCharacter(), SourceCharacter, VisualsOnlySpec);
}

void UCombatForgeParryAbility::ApplyImpactTimeDilation(const FCombatForgeTimeDilationRequest& Request,
	ACombatForgeCharacter* SourceCharacter) const
{
	if (ACombatForgeCharacter* DefenderCharacter = GetCharacter())
	{
		if (UCombatForgeTimeDilationComponent* DefenderTimeDilation =
			DefenderCharacter->GetTimeDilationComponent())
		{
			DefenderTimeDilation->RequestActorTimeDilation(Request);
		}
	}

	if (SourceCharacter != nullptr)
	{
		if (UCombatForgeTimeDilationComponent* AttackerTimeDilation =
			SourceCharacter->GetTimeDilationComponent())
		{
			AttackerTimeDilation->RequestActorTimeDilation(Request);
		}
	}
}
