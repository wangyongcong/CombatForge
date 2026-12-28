// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystemComponent.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Misc/AutomationTest.h"
#include "StateTreeEvents.h"
#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FCombatForgeGameplayEventHandler MakeRelay(FGameplayTag Output, int32 Priority = 0, bool bConsume = false)
	{
		FCombatForgeGameplayEventHandler Handler;
		Handler.EventTag = CombatForgeTags::CombatForge_Event_Roll;
		Handler.GameplayEventTag = Output;
		Handler.Priority = Priority;
		Handler.bConsumeEvent = bConsume;
		return Handler;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeHandlerMutationTest,
	"CombatForge.StateTree.Handlers.Mutation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeHandlerMutationTest::RunTest(const FString& Parameters)
{
	using namespace CombatForgeTags;
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	auto* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	auto& Queue = Character->GetSharedCharacterState()->EventHandlerQueue;
	auto& Callbacks = Character->GetAbilitySystemComponent()->GenericGameplayEventCallbacks;
	const FStateTreeSharedEvent Event(CombatForge_Event_Roll, {}, NAME_None);
	const auto First = MakeRelay(CombatForge_Event_Jump, 10);
	const auto Removed = MakeRelay(CombatForge_Event_Fall);
	const auto Last = MakeRelay(CombatForge_Event_Landed);
	const auto Added = MakeRelay(CombatForge_Event_Crouch);
	const FDelegateHandle RemovedHandle = Queue.RegisterEventHandler(FConstStructView::Make(Removed));
	const FDelegateHandle FirstHandle = Queue.RegisterEventHandler(FConstStructView::Make(First));
	const FDelegateHandle LastHandle = Queue.RegisterEventHandler(FConstStructView::Make(Last));
	FDelegateHandle AddedHandle;

	FString Order;
	Callbacks.FindOrAdd(First.GameplayEventTag).AddLambda([&](const FGameplayEventData*)
	{
		Order += TEXT("A");
		if (Order.Len() == 1)
		{
			Queue.UnregisterEventHandler(RemovedHandle);
			AddedHandle = Queue.RegisterEventHandler(FConstStructView::Make(Added));
		}
	});
	Callbacks.FindOrAdd(Removed.GameplayEventTag).AddLambda([&](const FGameplayEventData*) { Order += TEXT("B"); });
	Callbacks.FindOrAdd(Last.GameplayEventTag).AddLambda([&](const FGameplayEventData*) { Order += TEXT("C"); });
	Callbacks.FindOrAdd(Added.GameplayEventTag).AddLambda([&](const FGameplayEventData*) { Order += TEXT("D"); });

	bool bConsumed = true;
	TestTrue(TEXT("Relay handled"), Queue.ProcessEvent(Character, Event, bConsumed));
	TestFalse(TEXT("Non-consuming relays continue"), bConsumed);
	TestEqual(TEXT("Skip removal and defer addition"), Order, FString(TEXT("AC")));
	Queue.ProcessEvent(Character, Event, bConsumed);
	TestEqual(TEXT("Next dispatch includes addition in stable order"), Order, FString(TEXT("ACACD")));
	Queue.UnregisterEventHandler(FirstHandle);
	Queue.UnregisterEventHandler(LastHandle);
	Queue.UnregisterEventHandler(AddedHandle);
	TestFalse(TEXT("Last removal releases the tag"), Queue.ProcessEvent(Character, Event, bConsumed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeHandlerLifetimeTest,
	"CombatForge.StateTree.Handlers.Lifetime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeHandlerLifetimeTest::RunTest(const FString& Parameters)
{
	using namespace CombatForgeTags;
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	auto* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	auto& Queue = Character->GetSharedCharacterState()->EventHandlerQueue;
	auto& Callbacks = Character->GetAbilitySystemComponent()->GenericGameplayEventCallbacks;
	const FStateTreeSharedEvent Event(CombatForge_Event_Roll, {}, NAME_None);
	const auto Relay = MakeRelay(CombatForge_Event_Landed);
	int32 Calls = 0;
	Callbacks.FindOrAdd(Relay.GameplayEventTag).AddLambda([&](const FGameplayEventData*) { ++Calls; });

	const FDelegateHandle Stale = Queue.RegisterEventHandler(FConstStructView::Make(Relay));
	Callbacks.FindOrAdd(CombatForge_Event_Jump).AddLambda([&](const FGameplayEventData*)
	{
		Queue.Reset();
		for (int32 Index = 0; Index < 32; ++Index)
		{
			const FDelegateHandle Handle = Queue.RegisterEventHandler(FConstStructView::Make(Relay));
			if (Index % 2 == 0)
			{
				Queue.UnregisterEventHandler(Handle);
			}
		}
		Queue.UnregisterEventHandler(Stale);
		bool bNestedConsumed = false;
		TestTrue(TEXT("Nested dispatch sees replacement registrations"), Queue.ProcessEvent(Character, Event, bNestedConsumed));
		TestFalse(TEXT("Nested consumption is independent"), bNestedConsumed);
	});

	// The source goes out of scope before the first dispatch.
	const FDelegateHandle Outer = Queue.RegisterEventHandler(FConstStructView::Make(MakeRelay(CombatForge_Event_Jump, 10, true)));
	bool bConsumed = false;
	TestTrue(TEXT("Reset during a callback preserves its result"), Queue.ProcessEvent(Character, Event, bConsumed) && bConsumed);
	TestEqual(TEXT("Only the surviving nested registrations fire"), Calls, 16);
	Queue.UnregisterEventHandler(Outer);
	Queue.ProcessEvent(Character, Event, bConsumed);
	TestEqual(TEXT("Expired handles cannot remove replacements"), Calls, 32);

	const FDelegateHandle Blocker = Queue.RegisterEventHandler(FConstStructView::Make(MakeRelay(CombatForge_Event_Fall, 10, true)));
	Queue.ProcessEvent(Character, Event, bConsumed);
	TestTrue(TEXT("High priority consumer stops lower priorities"), bConsumed && Calls == 32);
	Queue.UnregisterEventHandler(Blocker);
	Queue.Reset();
	TestFalse(TEXT("No handlers after reset"), Queue.ProcessEvent(Character, Event, bConsumed));
	return true;
}

#endif
