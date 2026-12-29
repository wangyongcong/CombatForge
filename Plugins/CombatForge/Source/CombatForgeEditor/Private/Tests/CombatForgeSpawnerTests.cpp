// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tests/CombatForgeSpawnerTestTypes.h"

#include "AbilitySystemComponent.h"
#include "Common/CombatForgeGameplayTags.h"
#include "EngineUtils.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSpawnerTestTypes)

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeTimedSpawnerTest, "CombatForge.Ability.Spawner.Timed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeTimedSpawnerTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	AActor* Owner = World.GetTestWorld()->SpawnActor<AActor>();
	auto* Spawner = NewObject<UCombatForgeTestTimedSpawner>(Owner);
	AActor* Spawn = nullptr;
	Spawner->OnActorSpawned.AddLambda([&](AActor* Actor) { Spawn = Actor; });
	Spawner->StartSpawner(Owner, nullptr);
	if (!TestNotNull(TEXT("Initial spawn"), Spawn))
	{
		return false;
	}

	const FName Callback(TEXT("HandleSpawnedActorDestroyed"));
	TestTrue(TEXT("Capped spawner watches its live actor"), Spawn->OnDestroyed.Contains(Spawner, Callback));
	Spawn->Destroy();
	Spawn = nullptr;
	World.TickTestWorld();
	World.TickTestWorld(0.25f);
	if (!TestNotNull(TEXT("Actor destruction wakes a capped spawner"), Spawn))
	{
		return false;
	}

	Spawner->StopSpawner(false);
	TestFalse(TEXT("Stopped spawner releases its live actor"), Spawn->OnDestroyed.Contains(Spawner, Callback));

	Spawn = nullptr;
	Spawner->OnActorSpawned.AddLambda([&](AActor* Actor)
	{
		Spawn = Actor;
		Spawner->StopSpawner(true);
	});
	Spawner->StartSpawner(Owner, nullptr);
	if (!TestNotNull(TEXT("Restart spawns a fresh actor"), Spawn))
	{
		return false;
	}
	TestFalse(TEXT("Cancellation inside the spawn callback prevents a late binding"),
		Spawn->OnDestroyed.Contains(Spawner, Callback));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeMeleeSpawnerTest, "CombatForge.Ability.Spawner.Melee",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMeleeSpawnerTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
	const auto Handle = ASC->GiveAbility(FGameplayAbilitySpec(UCombatForgeTestMeleeAbility::StaticClass()));
	auto* Ability = CastChecked<UCombatForgeTestMeleeAbility>(ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
	const FGameplayTag Tag = CombatForgeTags::CombatForge_Event_AbilityStarted;
	Ability->Configure(Tag);
	FGameplayEventData Payload;
	Payload.EventTag = Tag;
	TestTrue(TEXT("Activate melee"), ASC->TryActivateAbility(Handle));
	ASC->HandleGameplayEvent(Tag, &Payload);
	ASC->HandleGameplayEvent(Tag, &Payload);

	TArray<ACombatForgeTestSpawn*> Actors;
	for (TActorIterator<ACombatForgeTestSpawn> It(World.GetTestWorld()); It; ++It)
	{
		Actors.Add(*It);
	}
	if (!TestEqual(TEXT("Each event starts an independent capped copy"), Actors.Num(), 2))
	{
		return false;
	}
	Actors.Sort([](const ACombatForgeTestSpawn& A, const ACombatForgeTestSpawn& B) { return A.Index < B.Index; });
	TestEqual(TEXT("First index"), Actors[0]->Index, 0);
	TestEqual(TEXT("Second index"), Actors[1]->Index, 1);
	ASC->CancelAbilityHandle(Handle);
	for (ACombatForgeTestSpawn* Actor : Actors)
	{
		TestTrue(TEXT("Melee projectiles survive cancellation"), IsValid(Actor));
		TestFalse(TEXT("Cancellation detaches each runtime spawner"), Actor->OnDestroyed.IsBound());
	}

	TestTrue(TEXT("Reactivate melee"), ASC->TryActivateAbility(Handle));
	ASC->HandleGameplayEvent(Tag, &Payload);
	int32 NewCount = 0;
	for (TActorIterator<ACombatForgeTestSpawn> It(World.GetTestWorld()); It; ++It)
	{
		if (!Actors.Contains(*It))
		{
			++NewCount;
			TestEqual(TEXT("Index resets on reactivation"), It->Index, 0);
			Actors.Add(*It);
		}
	}
	TestEqual(TEXT("Only one listener after reactivation"), NewCount, 1);
	Character->Destroy();
	TestFalse(TEXT("Owner destruction detaches the last copy"), Actors.Last()->OnDestroyed.IsBound());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeSummonSpawnerTest, "CombatForge.Ability.Spawner.Summon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeSummonSpawnerTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
	const auto Handle = ASC->GiveAbility(FGameplayAbilitySpec(UCombatForgeTestSummonAbility::StaticClass()));
	auto* Ability = CastChecked<UCombatForgeTestSummonAbility>(ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
	Ability->Configure();
	TestTrue(TEXT("Activate summon without a montage"), ASC->TryActivateAbility(Handle));
	TActorIterator<ACombatForgeTestSpawn> It(World.GetTestWorld());
	if (!TestTrue(TEXT("Summon spawns immediately"), !!It))
	{
		return false;
	}
	ACombatForgeTestSpawn* Summon = *It;
	TestEqual(TEXT("Summon receives its index"), Summon->Index, 0);
	const FGameplayTag AbilityTag = CombatForgeTags::CombatForge_Event_SpecialAttack;
	TestTrue(TEXT("Summon publishes its tag"), Character->GetSharedCharacterState()->HasStateTag(AbilityTag));
	ASC->SetAvatarActor(nullptr);
	TestFalse(TEXT("Losing the avatar ends the active summon"), Ability->IsActive());
	TestFalse(TEXT("Original character releases its tag"), Character->GetSharedCharacterState()->HasStateTag(AbilityTag));
	TestFalse(TEXT("Summon end action still runs after avatar loss"), IsValid(Summon));

	ASC->SetAvatarActor(Character);
	TestTrue(TEXT("Reactivate summon after avatar restoration"), ASC->TryActivateAbility(Handle));
	TActorIterator<ACombatForgeTestSpawn> NewSpawn(World.GetTestWorld());
	if (!TestTrue(TEXT("Reactivation starts a new summon"), !!NewSpawn))
	{
		return false;
	}
	ACombatForgeTestSpawn* NextSummon = *NewSpawn;
	World.TickTestWorld();
	World.TickTestWorld(0.15f);
	TestFalse(TEXT("Hold completion ends the ability"), Ability->IsActive());
	TestFalse(TEXT("Hold completion applies the end action"), IsValid(NextSummon));

	Ability->UseEndCallback();
	TestTrue(TEXT("Reactivate with end callback"), ASC->TryActivateAbility(Handle));
	TActorIterator<ACombatForgeTestSpawn> LastSpawn(World.GetTestWorld());
	if (!TestTrue(TEXT("Summon available before cancellation"), !!LastSpawn))
	{
		return false;
	}
	ACombatForgeTestSpawn* Destroyed = *LastSpawn;
	Destroyed->Destroy();
	ASC->CancelAbilityHandle(Handle);
	TestFalse(TEXT("Destroyed summons receive no end callback"), Destroyed->bEnded);
	return true;
}

#endif
