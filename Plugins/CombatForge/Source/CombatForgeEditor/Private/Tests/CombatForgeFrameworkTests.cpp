// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeAttributeSet.h"
#include "Ability/CombatForgeLibrary.h"
#include "Animation/AnimNotifyState_AttackInputWindow.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCharacterHitTest,
	"CombatForge.Framework.CharacterHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCharacterHitTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Source = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	ACombatForgeCharacter* Target = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>(
		FVector(300.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Source"), Source) || !TestNotNull(TEXT("Target"), Target))
	{
		return false;
	}

	UAbilitySystemComponent* ASC = Target->GetAbilitySystemComponent();
	TestTrue(TEXT("Character owns the ASC's attributes"), ASC->GetSet<UCombatForgeAttributeSet>() == Target->GetAttributeSet());
	ASC->SetNumericAttributeBase(UCombatForgeAttributeSet::GetWalkSpeedAttribute(), 350.0f);
	TestEqual(TEXT("Walk speed follows GAS"), Target->GetCharacterMovement()->MaxWalkSpeed, 350.0f);

	FCombatForgeHitSpec Spec;
	Spec.HitModifierTags.AddTag(CombatForgeTags::CombatForge_Trace_Parryable);
	Spec.bUseImpactTimeDilation = true;
	Spec.ImpactTimeDilationScope = ECombatForgeHitStopScope::TargetOnly;
	Spec.ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::ConfirmedHit;
	Spec.ImpactTimeDilation.Duration = 1.0f;
	Spec.ImpactTimeDilation.TimeScale = 0.25f;
	const FCombatForgeHitProcessResult Result = UCombatForgeLibrary::ProcessHit(Source, Target, FHitResult(), Spec);
	TestTrue(TEXT("Target accepts contact"), Result.bProcessed && !Result.bConsumedByHitHandler);
	TestTrue(TEXT("Hit preserves modifiers"), Result.HitPayload.HitModifierTags == Spec.HitModifierTags);
	TestEqual(TEXT("Only target slows on contact"), Target->CustomTimeDilation, 0.25f);
	TestEqual(TEXT("Source remains at full speed"), Source->CustomTimeDilation, 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeAttackWindowTest,
	"CombatForge.Framework.OverlappingAttackWindows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeAttackWindowTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	if (!TestNotNull(TEXT("Character"), Character))
	{
		return false;
	}

	UAnimNotifyState_AttackInputWindow* Window = NewObject<UAnimNotifyState_AttackInputWindow>();
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	const FGameplayTag Tag = CombatForgeTags::CombatForge_State_InputWindow;
	const UCombatForgeCharacterState* State = Character->GetSharedCharacterState();
	Window->NotifyBegin(Mesh, nullptr, 1.0f, {});
	Window->NotifyBegin(Mesh, nullptr, 1.0f, {});
	Window->NotifyEnd(Mesh, nullptr, {});
	TestTrue(TEXT("Second window remains open"), State->HasStateTag(Tag));
	Window->NotifyEnd(Mesh, nullptr, {});
	TestFalse(TEXT("Last window closes the tag"), State->HasStateTag(Tag));
	return true;
}

#endif
