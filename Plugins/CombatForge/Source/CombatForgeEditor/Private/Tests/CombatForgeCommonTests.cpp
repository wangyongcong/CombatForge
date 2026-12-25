// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeGameplayTags.h"
#include "Common/CombatForgeRootMotionSource.h"
#include "Common/CombatForgeUtility.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeNativeTagNamesTest,
	"CombatForge.Common.NativeTagNames",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeNativeTagNamesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("PostureBroken state tag is defined"),
		CombatForgeTags::CombatForge_State_PostureBroken.GetTag().ToString(), FString(TEXT("CombatForge.State.PostureBroken")));
	TestEqual(TEXT("RollStopped tag matches its symbol"),
		CombatForgeTags::CombatForge_Event_RollStopped.GetTag().ToString(), FString(TEXT("CombatForge.Event.RollStopped")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeMoveInterpolationPreserveZTest,
	"CombatForge.Common.MoveInterpolation.PreserveZConverges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMoveInterpolationPreserveZTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("Test world is created"), World.CreateTestWorld(EWorldType::Game)))
	{
		return false;
	}

	AActor* Actor = World.GetTestWorld()->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Actor);
	Actor->SetRootComponent(Root);
	Root->RegisterComponent();
	UProjectileMovementComponent* Movement = NewObject<UProjectileMovementComponent>(Actor);
	Movement->SetUpdatedComponent(Root);

	CombatForgeUtility::FMoveInterpolationParams Params;
	Params.Mode = ECombatForgeMoveInterpolationMode::Decay;
	const FVector Target(100.0, 0.0, 500.0);
	constexpr float SettledTime = 10.0f;
	FHitResult Hit;

	Params.bPreserveCurrentZ = true;
	const CombatForgeUtility::MoveInterpolationResult Result = CombatForgeUtility::EvaluateMoveInterpolationAtTime(
		*Movement, Params, FVector::ZeroVector, Target, SettledTime, Hit);
	TestTrue(TEXT("A height difference does not keep a Z-preserving move running"),
		Result == CombatForgeUtility::MoveInterpolationResult::Succeeded);
	TestTrue(TEXT("Current height is preserved"), FMath::IsNearlyZero(Actor->GetActorLocation().Z));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeGuardHitDirectionAtOriginTest,
	"CombatForge.Common.GuardHitDirection.ContactAtWorldOrigin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeGuardHitDirectionAtOriginTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("Test world is created"), World.CreateTestWorld(EWorldType::Game)))
	{
		return false;
	}

	// Faces +X from (0, -50, 0), so the world origin is directly to the right while the normal points forward.
	AActor* Victim = World.GetTestWorld()->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Victim);
	Victim->SetRootComponent(Root);
	Root->RegisterComponent();
	Victim->SetActorLocation(FVector(0.0, -50.0, 0.0));

	TestTrue(TEXT("A contact at the world origin is used as a contact"),
		CombatForgeUtility::CalculateGuardHitDirection(*Victim, FVector::ZeroVector, FVector::ForwardVector)
			== ECombatForgeDirection::Right);
	TestTrue(TEXT("A contact on the victim's axis falls back to the hit normal"),
		CombatForgeUtility::CalculateGuardHitDirection(*Victim, Victim->GetActorLocation(), FVector::ForwardVector)
			== ECombatForgeDirection::Front);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeMoveInterpolationRootMotionMatchesTest,
	"CombatForge.Common.RootMotionSource.MatchesAllParams",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMoveInterpolationRootMotionMatchesTest::RunTest(const FString& Parameters)
{
	const FRootMotionSource_MoveInterpolation Source;
	FRootMotionSource_MoveInterpolation Other;
	TestTrue(TEXT("Identical sources match"), Source.Matches(&Other));

	Other.InterpolationParams.Curve = NewObject<UCurveFloat>();
	TestFalse(TEXT("A different curve does not match"), Source.Matches(&Other));

	Other = FRootMotionSource_MoveInterpolation();
	Other.InterpolationParams.DecayRate += 1.0f;
	TestFalse(TEXT("A different decay rate does not match"), Source.Matches(&Other));

	Other = FRootMotionSource_MoveInterpolation();
	Other.InterpolationParams.bPreserveCurrentZ = true;
	TestFalse(TEXT("A different Z policy does not match"), Source.Matches(&Other));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
