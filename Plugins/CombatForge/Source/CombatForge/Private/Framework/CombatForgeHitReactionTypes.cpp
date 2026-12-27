// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeHitReactionTypes.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	bool ResolveKnockbackDirection(const ACombatForgeCharacter& Character, const FVector& HitNormal,
		const AActor* SourceActor, FVector& OutDirection)
	{
		if (SourceActor != nullptr)
		{
			OutDirection = Character.GetActorLocation() - SourceActor->GetActorLocation();
			OutDirection.Z = 0.0f;
			if (OutDirection.Normalize())
			{
				return true;
			}
		}

		OutDirection = -HitNormal;
		OutDirection.Z = 0.0f;
		return OutDirection.Normalize();
	}
}

void CombatForgeKnockback::Apply(ACombatForgeCharacter& Character, ECombatForgeKnockbackMode Mode,
	float Strength, float KnockUpStrength, const FVector& HitNormal, const AActor* SourceActor)
{
	if (Mode == ECombatForgeKnockbackMode::None)
	{
		return;
	}

	if (Strength <= 0.0f && (Mode != ECombatForgeKnockbackMode::Launch || KnockUpStrength <= 0.0f))
	{
		return;
	}

	FVector Direction = FVector::ZeroVector;
	if (!ResolveKnockbackDirection(Character, HitNormal, SourceActor, Direction))
	{
		return;
	}

	FVector KnockbackVector = Direction * Strength;
	switch (Mode)
	{
	case ECombatForgeKnockbackMode::GroundedImpulse:
		if (UCharacterMovementComponent* MovementComponent = Character.GetCharacterMovement())
		{
			MovementComponent->AddImpulse(KnockbackVector, true);
		}
		break;

	case ECombatForgeKnockbackMode::Launch:
		KnockbackVector.Z += KnockUpStrength;
		Character.LaunchCharacter(KnockbackVector, true, true);
		break;

	default:
		break;
	}
}

void FCombatForgeKnockbackConfig::Apply(ACombatForgeCharacter& Character, const FCombatForgeHitData& HitData,
	const AActor* SourceActor) const
{
	if (HitData.KnockbackMode == ECombatForgeKnockbackMode::None)
	{
		return;
	}

	float EffectiveStrength = HitData.KnockbackStrength;
	if (const UAbilitySystemComponent* AbilitySystemComponent = Character.GetAbilitySystemComponent())
	{
		if (!ImmunityTags.IsEmpty() && AbilitySystemComponent->HasAnyMatchingGameplayTags(ImmunityTags))
		{
			return;
		}

		if (!BlockingTags.IsEmpty() && AbilitySystemComponent->HasAnyMatchingGameplayTags(BlockingTags))
		{
			EffectiveStrength *= BlockingScale;
		}
	}

	CombatForgeKnockback::Apply(Character, HitData.KnockbackMode, EffectiveStrength,
		HitData.KnockUpStrength, HitData.HitNormal, SourceActor);
}
