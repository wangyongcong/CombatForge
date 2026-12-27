// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeEnemyState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeAbilitySelectionContextTest,
	"CombatForge.AI.AbilitySelection.RecentUseContext",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeAbilitySelectionContextTest::RunTest(const FString& Parameters)
{
	const FGameplayTag FirstAbilityTag = CombatForgeTags::CombatForge_Event_AbilityStarted;
	const FGameplayTag SecondAbilityTag = CombatForgeTags::CombatForge_Event_AbilityStopped;

	FCombatForgeAbilitySelectionContext FirstActorContext;
	FirstActorContext.RecentUseWindowSize = 3;
	FirstActorContext.RecentUsePenaltyFactor = 0.5f;
	FirstActorContext.RecordAbilityUse(FirstAbilityTag);
	FirstActorContext.RecordAbilityUse(FirstAbilityTag);
	FirstActorContext.RecordAbilityUse(SecondAbilityTag);

	TestEqual(TEXT("Context counts repeated ability tags"),
		FirstActorContext.GetRecentUseCount(FirstAbilityTag), 2);
	TestEqual(TEXT("Penalty is applied once per recent use"),
		FirstActorContext.GetEffectiveWeight(8.0f, FirstAbilityTag), 2.0f);

	FirstActorContext.RecordAbilityUse(SecondAbilityTag);
	TestEqual(TEXT("Oldest use leaves the fixed-size window"),
		FirstActorContext.GetRecentUseCount(FirstAbilityTag), 1);
	TestEqual(TEXT("History remains bounded by the configured window"),
		FirstActorContext.RecentAbilityTags.Num(), 3);

	FCombatForgeAbilitySelectionContext SecondActorContext;
	TestEqual(TEXT("Separate actors do not share recent-use history"),
		SecondActorContext.GetRecentUseCount(FirstAbilityTag), 0);

	return true;
}

#endif
