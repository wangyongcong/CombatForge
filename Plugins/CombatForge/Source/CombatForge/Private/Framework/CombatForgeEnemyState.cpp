// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeEnemyState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeEnemyState)

int32 FCombatForgeAbilitySelectionContext::GetRecentUseCount(const FGameplayTag AbilityTag) const
{
	if (!AbilityTag.IsValid())
	{
		return 0;
	}

	int32 UseCount = 0;
	for (const FGameplayTag RecentAbilityTag : RecentAbilityTags)
	{
		UseCount += RecentAbilityTag == AbilityTag ? 1 : 0;
	}
	return UseCount;
}

float FCombatForgeAbilitySelectionContext::GetEffectiveWeight(const float BaseWeight,
	const FGameplayTag AbilityTag) const
{
	const float PenaltyFactor = FMath::Clamp(RecentUsePenaltyFactor, 0.01f, 1.0f);
	return FMath::Max(BaseWeight, 0.0f) * FMath::Pow(PenaltyFactor, GetRecentUseCount(AbilityTag));
}

void FCombatForgeAbilitySelectionContext::RecordAbilityUse(const FGameplayTag AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return;
	}

	const int32 WindowSize = FMath::Max(RecentUseWindowSize, 0);
	if (WindowSize == 0)
	{
		RecentAbilityTags.Reset();
		return;
	}

	RecentAbilityTags.Add(AbilityTag);
	const int32 ExcessEntries = RecentAbilityTags.Num() - WindowSize;
	if (ExcessEntries > 0)
	{
		RecentAbilityTags.RemoveAt(0, ExcessEntries, EAllowShrinking::No);
	}
}
