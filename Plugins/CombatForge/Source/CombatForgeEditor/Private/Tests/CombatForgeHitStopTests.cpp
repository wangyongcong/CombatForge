// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "TimeDilation/CombatForgeTimeDilationComponent.h"
#include "TimeDilation/CombatForgeTimeDilationSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CombatForgeHitStopTests
{
	class FScopedTestWorld
	{
	public:
		FScopedTestWorld()
		{
			const FName WorldName = MakeUniqueObjectName(
				nullptr, UWorld::StaticClass(), TEXT("CombatForgeHitStopTestWorld"),
				EUniqueObjectNameOptions::GloballyUnique);
			World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage());
			if (World != nullptr)
			{
				World->AddToRoot();
				FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
				WorldContext.SetCurrentWorld(World);
				World->InitializeActorsForPlay(FURL());
			}
		}

		~FScopedTestWorld()
		{
			if (World != nullptr)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
				World->RemoveFromRoot();
			}
		}

		UWorld* Get() const { return World; }

	private:
		TObjectPtr<UWorld> World = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeHitStopTriggerPolicyTest,
	"CombatForge.HitStop.TriggerPolicy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeHitStopTriggerPolicyTest::RunTest(const FString& Parameters)
{
	FCombatForgeHitSpec HitSpec;
	FCombatForgeHitProcessResult Result;
	HitSpec.bUseImpactTimeDilation = true;
	Result.bProcessed = true;

	HitSpec.ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::ConfirmedHit;
	TestTrue(TEXT("A confirmed authored hit can trigger without attribute damage"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));

	Result.bConsumedByHitHandler = true;
	TestFalse(TEXT("A consumed hit never triggers the attack's normal hit stop"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));
	Result.bConsumedByHitHandler = false;

	HitSpec.ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::DamageOrPosture;
	TestFalse(TEXT("An empty contact does not qualify as damage or posture"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));
	Result.AppliedShieldDamage = 10.0f;
	Result.AppliedDamage = 10.0f;
	TestTrue(TEXT("Shield damage qualifies as meaningful damage"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));

	HitSpec.ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::HealthDamage;
	TestFalse(TEXT("Shield-only damage does not qualify as health damage"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));
	Result.AppliedHealthDamage = 5.0f;
	TestTrue(TEXT("Actual health loss qualifies as health damage"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));

	HitSpec.bUseImpactTimeDilation = false;
	TestFalse(TEXT("An attack which disables hit stop never triggers"),
		UCombatForgeLibrary::ShouldApplyImpactTimeDilation(Result, HitSpec));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeActorTimeDilationPriorityTest,
	"CombatForge.HitStop.ActorPriorityAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeActorTimeDilationPriorityTest::RunTest(const FString& Parameters)
{
	CombatForgeHitStopTests::FScopedTestWorld TestWorld;
	UWorld* World = TestWorld.Get();
	if (!TestNotNull(TEXT("The test world was created"), World))
	{
		return false;
	}

	AActor* Actor = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("The test actor was spawned"), Actor))
	{
		return false;
	}

	UCombatForgeTimeDilationComponent* Component =
		NewObject<UCombatForgeTimeDilationComponent>(Actor, TEXT("HitStopTestComponent"));
	Actor->AddInstanceComponent(Component);
	Component->RegisterComponent();

	FCombatForgeTimeDilationRequest Request;
	Request.TimeScale = 0.4f;
	Request.Duration = 1.0f;
	Request.Priority = 10;
	Component->RequestActorTimeDilation(Request);
	TestTrue(TEXT("The first actor request is applied"), FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.4f));

	Component->RequestVisualHitStopFreeze(0.1f, 20);
	TestTrue(TEXT("The visual overlay fully freezes the active slowdown"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.001f));
	Component->ClearVisualHitStopFreeze();
	TestTrue(TEXT("Ending the visual freeze resumes the underlying slowdown"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.4f));

	Request.TimeScale = 0.1f;
	Request.Priority = 5;
	Component->RequestActorTimeDilation(Request);
	TestTrue(TEXT("A lower-priority request cannot replace the active request"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.4f));

	Request.TimeScale = 0.2f;
	Request.Priority = 20;
	Component->RequestActorTimeDilation(Request);
	TestTrue(TEXT("A higher-priority request replaces the active request"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.2f));

	Component->ClearActorTimeDilation();
	TestTrue(TEXT("Clearing restores the original actor time dilation"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 1.0f));

	Request.TimeScale = 0.3f;
	Request.Priority = 25;
	Component->RequestActorTimeDilation(Request);
	Component->RequestVisualHitStopFreeze(1.0f, 25);
	Component->ClearActorTimeDilation();
	TestTrue(TEXT("Ending the underlying slowdown does not interrupt an active visual freeze"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.001f));
	Component->ClearVisualHitStopFreeze();
	TestTrue(TEXT("A freeze outliving its slowdown restores the original actor value"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 1.0f));

	Request.TimeScale = 0.0f;
	Request.Priority = 30;
	Component->RequestActorTimeDilation(Request);
	TestTrue(TEXT("A zero scale is clamped to a restorable positive value"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.001f));
	Component->ClearActorTimeDilation();

	Request.TimeScale = 0.2f;
	Request.Duration = 0.001f;
	Request.Priority = 40;
	Component->RequestActorTimeDilation(Request);
	World->Tick(LEVELTICK_All, 0.01f);
	Component->TickComponent(0.01f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Actor hit stop ends after its real-time duration"), Component->IsActorTimeDilationActive());
	TestTrue(TEXT("Timed actor restoration returns the original value"),
		FMath::IsNearlyEqual(Actor->CustomTimeDilation, 1.0f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeGlobalTimeDilationPriorityTest,
	"CombatForge.HitStop.GlobalPriorityAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeGlobalTimeDilationPriorityTest::RunTest(const FString& Parameters)
{
	CombatForgeHitStopTests::FScopedTestWorld TestWorld;
	UWorld* World = TestWorld.Get();
	if (!TestNotNull(TEXT("The test world was created"), World))
	{
		return false;
	}

	UCombatForgeTimeDilationSubsystem* Subsystem = World->GetSubsystem<UCombatForgeTimeDilationSubsystem>();
	if (!TestNotNull(TEXT("The global time dilation subsystem was created"), Subsystem))
	{
		return false;
	}

	FCombatForgeTimeDilationRequest Request;
	Request.TimeScale = 0.25f;
	Request.Duration = 1.0f;
	Request.Priority = 10;
	Subsystem->RequestGlobalTimeDilation(Request);
	TestTrue(TEXT("The first global request is applied"),
		FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation, 0.25f));

	Request.TimeScale = 0.05f;
	Request.Priority = 5;
	Subsystem->RequestGlobalTimeDilation(Request);
	TestTrue(TEXT("A lower-priority global request is ignored"),
		FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation, 0.25f));

	Request.TimeScale = 0.1f;
	Request.Priority = 20;
	Subsystem->RequestGlobalTimeDilation(Request);
	TestTrue(TEXT("A higher-priority global request replaces the active request"),
		FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation, 0.1f));

	Subsystem->ClearGlobalTimeDilation();
	TestTrue(TEXT("Clearing restores the original global time dilation"),
		FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation, 1.0f));

	Request.TimeScale = 0.1f;
	Request.Duration = 0.001f;
	Request.Priority = 30;
	Subsystem->RequestGlobalTimeDilation(Request);
	World->Tick(LEVELTICK_All, 0.01f);
	Subsystem->Tick(0.01f);
	TestFalse(TEXT("Global hit stop ends after its real-time duration"),
		Subsystem->IsGlobalTimeDilationActive());
	TestTrue(TEXT("Timed global restoration returns the original value"),
		FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation, 1.0f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeVisualHitStopShakeTest,
	"CombatForge.HitStop.VisualShakeAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeVisualHitStopShakeTest::RunTest(const FString& Parameters)
{
	CombatForgeHitStopTests::FScopedTestWorld TestWorld;
	UWorld* World = TestWorld.Get();
	if (!TestNotNull(TEXT("The test world was created"), World))
	{
		return false;
	}

	ACharacter* Character = World->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("The test character was spawned"), Character)
		|| !TestNotNull(TEXT("The test character has a mesh"), Character->GetMesh()))
	{
		return false;
	}

	UCombatForgeTimeDilationComponent* Component =
		NewObject<UCombatForgeTimeDilationComponent>(Character, TEXT("VisualShakeTestComponent"));
	Character->AddInstanceComponent(Component);
	Component->RegisterComponent();

	const FVector OriginalActorLocation = Character->GetActorLocation();
	const FVector OriginalMeshLocation = Character->GetMesh()->GetRelativeLocation();
	Component->RequestVisualHitStopShake(4.0f, 32.0f, 1.0f, 20);
	Component->TickComponent(0.0f, LEVELTICK_All, nullptr);

	TestTrue(TEXT("Visual shake becomes active"), Component->IsVisualHitStopShakeActive());
	TestTrue(TEXT("Visual shake offsets the mesh"),
		!Character->GetMesh()->GetRelativeLocation().Equals(OriginalMeshLocation));
	TestTrue(TEXT("Visual shake never moves the actor or capsule"),
		Character->GetActorLocation().Equals(OriginalActorLocation));

	Component->RequestVisualHitStopShake(20.0f, 32.0f, 1.0f, 10);
	Component->ClearVisualHitStopShake();
	TestFalse(TEXT("Clearing ends visual shake"), Component->IsVisualHitStopShakeActive());
	TestTrue(TEXT("Clearing restores the exact original mesh location"),
		Character->GetMesh()->GetRelativeLocation().Equals(OriginalMeshLocation));

	Component->RequestVisualHitStopShake(4.0f, 32.0f, 0.001f, 20);
	World->Tick(LEVELTICK_All, 0.01f);
	Component->TickComponent(0.01f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Timed visual shake ends after its real-time duration"),
		Component->IsVisualHitStopShakeActive());
	TestTrue(TEXT("Timed completion restores the exact original mesh location"),
		Character->GetMesh()->GetRelativeLocation().Equals(OriginalMeshLocation));

	FCombatForgeTimeDilationRequest SlowdownRequest;
	SlowdownRequest.TimeScale = 0.2f;
	SlowdownRequest.Duration = 1.0f;
	SlowdownRequest.Priority = 20;
	Component->RequestActorTimeDilation(SlowdownRequest);
	Component->RequestVisualHitStopShake(4.0f, 32.0f, 0.02f, 20);
	Component->RequestVisualHitStopFreeze(0.001f, 20);
	TestTrue(TEXT("Stop plus continuation begins with a full freeze"),
		FMath::IsNearlyEqual(Character->CustomTimeDilation, 0.001f));

	World->Tick(LEVELTICK_All, 0.01f);
	Component->TickComponent(0.01f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("The full stop ends before the shake tail"),
		Component->IsVisualHitStopFreezeActive());
	TestTrue(TEXT("The shake continues after the full stop"),
		Component->IsVisualHitStopShakeActive());
	TestTrue(TEXT("The standard slowdown resumes during the shake tail"),
		FMath::IsNearlyEqual(Character->CustomTimeDilation, 0.2f));

	World->Tick(LEVELTICK_All, 0.02f);
	Component->TickComponent(0.02f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("The shake tail ends at its own real-time deadline"),
		Component->IsVisualHitStopShakeActive());
	TestTrue(TEXT("Only the standard slowdown remains after the shake tail"),
		FMath::IsNearlyEqual(Character->CustomTimeDilation, 0.2f));
	Component->ClearActorTimeDilation();

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeNestedTimeTest, "CombatForge.HitStop.PauseAndStacking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeNestedTimeTest::RunTest(const FString& Parameters)
{
	CombatForgeHitStopTests::FScopedTestWorld TestWorld;
	UWorld* World = TestWorld.Get();
	auto* Actor = World->SpawnActor<ACharacter>();
	auto* Local = NewObject<UCombatForgeTimeDilationComponent>(Actor);
	Local->RegisterComponent();
	auto* Global = World->GetSubsystem<UCombatForgeTimeDilationSubsystem>();
	auto* Settings = World->GetWorldSettings();
	FCombatForgeTimeDilationRequest Request;
	Request.Duration = 0.1f;
	Request.TimeScale = 0.3f;
	Local->RequestActorTimeDilation(Request);
	Global->RequestGlobalTimeDilation(Request);
	Request.Duration = 0.02f;
	Request.TimeScale = 0.001f;
	Request.Priority = 1;
	Local->RequestActorTimeDilation(Request);
	Global->RequestGlobalTimeDilation(Request);
	Local->RequestVisualHitStopFreeze(0.01f, 1);
	Local->RequestVisualHitStopShake(2.f, 10.f, 0.01f, 1);
	auto Tick = [&](float Seconds)
	{
		World->Tick(LEVELTICK_All, Seconds);
		Global->Tick(Seconds);
		Local->TickComponent(Seconds, LEVELTICK_All, nullptr);
	};
	Settings->SetPauserPlayerState(World->SpawnActor<APlayerState>());
	Tick(0.2f);
	TestTrue(TEXT("Test world is paused"), World->IsPaused());
	TestTrue(TEXT("Pause preserves freeze and shake"), Local->IsVisualHitStopFreezeActive() && Local->IsVisualHitStopShakeActive());
	TestTrue(TEXT("Pause preserves global request"), FMath::IsNearlyEqual(Settings->TimeDilation, 0.001f));
	Settings->SetPauserPlayerState(nullptr);
	Tick(0.015f);
	TestFalse(TEXT("Visual freeze ends first"), Local->IsVisualHitStopFreezeActive());
	TestTrue(TEXT("Nested hitstop retains a safe combined scale"), Settings->TimeDilation * Actor->CustomTimeDilation >= 0.001f);
	Tick(0.015f);
	TestTrue(TEXT("Actor resumes underlying request"), FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.3f));
	TestTrue(TEXT("Global resumes underlying request"), FMath::IsNearlyEqual(Settings->TimeDilation, 0.3f));
	Tick(0.08f);
	TestFalse(TEXT("Both original deadlines expire"), Local->IsActorTimeDilationActive() || Global->IsGlobalTimeDilationActive());

	Request.TimeScale = 0.2f;
	const int64 LocalHandle = Local->RequestActorTimeDilation(Request);
	Request.TimeScale = 0.001f;
	const int64 Stronger = Local->RequestActorTimeDilation(Request);
	const int64 GlobalHandle = Global->RequestGlobalTimeDilation(Request);
	TestTrue(TEXT("Global floor updates active actors immediately"), FMath::IsNearlyEqual(Actor->CustomTimeDilation, 1.f));
	Global->CancelGlobalTimeDilation(GlobalHandle);
	TestTrue(TEXT("Equal priority keeps strongest slowdown"), FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.001f));
	Local->CancelActorTimeDilation(Stronger);
	TestTrue(TEXT("Cancel reveals weaker slowdown"), FMath::IsNearlyEqual(Actor->CustomTimeDilation, 0.2f));
	Local->CancelActorTimeDilation(LocalHandle);
	TestFalse(TEXT("Last handle releases actor"), Local->IsActorTimeDilationActive());
	return true;
}

#endif
