// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tests/CombatForgeAbilityLifecycleTestTypes.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifyState_ApplyEffect.h"
#include "Animation/AnimNotifyState_MovementMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeAbilityLifecycleTestTypes)

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeCommitTest, "CombatForge.Ability.FailedCommit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommitTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	auto* ASC = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>()->GetAbilitySystemComponent();
	const auto Handle = ASC->GiveAbility(FGameplayAbilitySpec(UCombatForgeTestFailedCommit::StaticClass()));
	ASC->TryActivateAbility(Handle);
	auto* Ability = CastChecked<UCombatForgeTestFailedCommit>(ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
	TestTrue(TEXT("Commit attempted"), Ability->bCommitAttempted);
	TestFalse(TEXT("Failed activation ends in GAS"), Ability->IsActive());
	TestFalse(TEXT("Unstarted ability skips ending callback"), Ability->bEndingCalled);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeRecoveryTest, "CombatForge.Ability.PartialInstantRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeRecoveryTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	auto* ASC = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>()->GetAbilitySystemComponent();
	const auto Stamina = UCombatForgeAttributeSet::GetStaminaAttribute();
	ASC->SetNumericAttributeBase(Stamina, 0.f);
	ASC->GiveAbility(FGameplayAbilitySpec(UCombatForgeTestRecovery::StaticClass()));
	World.TickTestWorld();
	World.TickTestWorld(0.03f);
	World.TickTestWorld(0.03f);
	TestEqual(TEXT("Depleted recovery applies only once"), ASC->GetNumericAttribute(Stamina), 10.f);
	TestEqual(TEXT("Normal recovery takes over"), ASC->GetGameplayEffectCount(
		UCombatForgeTestOngoingEffect::StaticClass(), nullptr), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeNotifyCleanupTest, "CombatForge.Animation.NotifyCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeNotifyCleanupTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	auto* Character = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	auto* Mesh = Character->GetMesh();
	auto* Movement = Character->GetCharacterMovement();
	auto* Mode = NewObject<UAnimNotifyState_MovementMode>();
	FAnimNotifyEventReference First, Second;
	First.SetNotifyInstanceID(1);
	Second.SetNotifyInstanceID(2);
	Mode->NotifyBegin(Mesh, nullptr, 1.f, First);
	Mode->NotifyEnd(Mesh, nullptr, First);
	TestTrue(TEXT("Ordinary exit uses authored end"), Movement->MovementMode == MOVE_Falling);
	Mode->NotifyBegin(Mesh, nullptr, 1.f, First);
	Movement->SetMovementMode(MOVE_Custom, 3);
	Mode->NotifyEnd(Mesh, nullptr, First);
	TestTrue(TEXT("Interruption preserves newer mode"), Movement->MovementMode == MOVE_Custom && Movement->CustomMovementMode == 3);

	auto* ASC = Character->GetAbilitySystemComponent();
	auto* Window = NewObject<UAnimNotifyState_ApplyEffect>();
	Window->EffectClass = UCombatForgeTestOngoingEffect::StaticClass();
	const auto External = ASC->ApplyGameplayEffectToSelf(GetDefault<UCombatForgeTestOngoingEffect>(), 1.f, ASC->MakeEffectContext());
	Window->NotifyBegin(Mesh, nullptr, 1.f, First);
	const auto BeforeSecond = ASC->GetActiveEffects(FGameplayEffectQuery());
	Window->NotifyBegin(Mesh, nullptr, 1.f, Second);
	Window->NotifyEnd(Mesh, nullptr, Second);
	TestEqual(TEXT("Only second window ends"), ASC->GetActiveEffects(FGameplayEffectQuery()).Num(), BeforeSecond.Num());
	for (const auto& Handle : BeforeSecond)
	{
		TestNotNull(TEXT("Earlier effect survives"), ASC->GetActiveGameplayEffect(Handle));
	}
	Window->NotifyEnd(Mesh, nullptr, First);
	Window->NotifyEnd(Mesh, nullptr, First);
	TestNotNull(TEXT("External effect survives repeated exit"), ASC->GetActiveGameplayEffect(External));
	TestEqual(TEXT("Both windows released"), ASC->GetGameplayEffectCount(Window->EffectClass, nullptr), 1);

	FBranchingPointNotifyPayload BranchA(Mesh, nullptr, nullptr, 12);
	FBranchingPointNotifyPayload BranchB(Mesh, nullptr, nullptr, 13);
	Window->BranchingPointNotifyBegin(BranchA);
	const auto BeforeBranchB = ASC->GetActiveEffects(FGameplayEffectQuery());
	Window->BranchingPointNotifyBegin(BranchB);
	Window->BranchingPointNotifyEnd(BranchB);
	for (const auto& Handle : BeforeBranchB)
	{
		TestNotNull(TEXT("Interrupting montage B leaves A intact"), ASC->GetActiveGameplayEffect(Handle));
	}
	Window->BranchingPointNotifyEnd(BranchA);
	TestEqual(TEXT("Branching points release their own effects"), ASC->GetGameplayEffectCount(Window->EffectClass, nullptr), 1);
	return true;
}

#endif
