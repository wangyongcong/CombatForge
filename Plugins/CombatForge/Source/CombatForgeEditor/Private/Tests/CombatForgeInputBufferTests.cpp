// Copyright Epic Games, Inc. All Rights Reserved.

#include "Input/CombatForgeInputBuffer.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Input/CombatForgeCommandCompiler.h"
#include "Input/CombatForgeCommandConfig.h"
#include "Input/CombatForgeActionInput.h"
#include "Input/CombatForgeCommandInput.h"
#include "Input/CombatForgeInputTextLogger.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"
#include "InputAction.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CombatForgeInputTestHelpers
{
	static constexpr uint16 DownForward =
		static_cast<uint16>(ECombatForgeInputToken::Down) |
		static_cast<uint16>(ECombatForgeInputToken::Forward);
	static constexpr uint16 DownBack =
		static_cast<uint16>(ECombatForgeInputToken::Down) |
		static_cast<uint16>(ECombatForgeInputToken::Back);
	static constexpr uint16 UpForward =
		static_cast<uint16>(ECombatForgeInputToken::Up) |
		static_cast<uint16>(ECombatForgeInputToken::Forward);
	static constexpr uint16 UpBack =
		static_cast<uint16>(ECombatForgeInputToken::Up) |
		static_cast<uint16>(ECombatForgeInputToken::Back);

	static void TickState(FCombatForgeInputBuffer& InputBuffer, uint16 StateBits, TArray<const FCombatForgeCommand*>& OutCommands)
	{
		InputBuffer.Tick(StateBits, OutCommands);
	}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCommandCompilerDeterminismTest,
	"CombatForge.Input.Compiler.DeterministicHashAndNormalize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommandCompilerDeterminismTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.DefaultInputWindowFrames = 20;

	FCombatForgeCommand Definition;
	Definition.Id = 10;
	Definition.CommandString = TEXT("  $D + x , > ~30a ");
	Definition.InputWindowFrames = 0;
	Definition.Priority = 7;

	TArray<FCombatForgeCompileMessage> FirstMessages;
	TArray<FCombatForgeCommand> FirstCompile{ Definition };
	const bool bFirstSucceeded = FCombatForgeCommandCompiler::CompileCommands(Settings, FirstCompile, FirstMessages);
	TestTrue(TEXT("Compiler accepts valid command definitions"), bFirstSucceeded);
	TestEqual(TEXT("Compiler emits exactly one compiled command"), FirstCompile.Num(), 1);
	TestEqual(TEXT("Compiler writes structured element data"), FirstCompile[0].Elements.Num(), 2);
	TestEqual(TEXT("Compiler preserves source command string"), FirstCompile[0].CommandString, FString(TEXT("  $D + x , > ~30a ")));

	TArray<FCombatForgeCommand> SecondCompile{ Definition };
	TArray<FCombatForgeCompileMessage> SecondMessages;
	const bool bSecondSucceeded = FCombatForgeCommandCompiler::CompileCommands(Settings, SecondCompile, SecondMessages);
	TestTrue(TEXT("Compiler remains deterministic across repeated compiles"), bSecondSucceeded);
	TestEqual(TEXT("Repeated compile preserves structured element count"), SecondCompile[0].Elements.Num(), FirstCompile[0].Elements.Num());
	TestEqual(TEXT("Repeated compile preserves first element mask"), SecondCompile[0].Elements[0].RequiredMask, FirstCompile[0].Elements[0].RequiredMask);

	const uint32 FirstHash = FCombatForgeCommandCompiler::ComputeSourceHash(Settings, FirstCompile);
	const uint32 SecondHash = FCombatForgeCommandCompiler::ComputeSourceHash(Settings, SecondCompile);
	TestEqual(TEXT("Source hash is deterministic"), SecondHash, FirstHash);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCommandConfigCacheValidityTest,
	"CombatForge.Input.Compiler.ConfigCacheValidity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommandConfigCacheValidityTest::RunTest(const FString& Parameters)
{
	UCombatForgeCommandConfig* Config = NewObject<UCombatForgeCommandConfig>();
	Config->RuntimeSettings.DefaultInputWindowFrames = 20;

	FCombatForgeCommand Definition;
	Definition.Id = 11;
	Definition.CommandString = TEXT("a,b");
	Config->Commands = { Definition };

	TestFalse(TEXT("Fresh assets start without a current compile"), Config->IsCompileCurrent());
	TestTrue(TEXT("Offline compile succeeds for valid assets"), Config->CompileOffline());
	TestEqual(TEXT("Offline compile writes structured elements back to the asset"), Config->Commands[0].Elements.Num(), 2);
	TestTrue(TEXT("Offline compile marks the asset current"), Config->IsCompileCurrent());

	Config->Commands[0].CommandString = TEXT("a,>b");
	TestFalse(TEXT("Editing source commands marks compile state stale"), Config->IsCompileCurrent());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCommandConfigAutoAssignIdsTest,
	"CombatForge.Input.Config.AutoAssignIds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommandConfigAutoAssignIdsTest::RunTest(const FString& Parameters)
{
	UCombatForgeCommandConfig* Config = NewObject<UCombatForgeCommandConfig>();

	FCombatForgeCommand Existing;
	Existing.Id = 7;
	Existing.CommandString = TEXT("a");

	FCombatForgeCommand MissingId;
	MissingId.Id = 0;
	MissingId.CommandString = TEXT("b");

	FCombatForgeCommand DuplicateId;
	DuplicateId.Id = 7;
	DuplicateId.CommandString = TEXT("c");

	Config->Commands = { Existing, MissingId, DuplicateId };

	FProperty* CommandsProperty = FindFProperty<FProperty>(
		UCombatForgeCommandConfig::StaticClass(),
		GET_MEMBER_NAME_CHECKED(UCombatForgeCommandConfig, Commands));
	TestNotNull(TEXT("Commands property exists for editor change notifications"), CommandsProperty);

	FPropertyChangedEvent ChangeEvent(CommandsProperty);
	Config->PostEditChangeProperty(ChangeEvent);

	TestEqual(TEXT("Existing valid ids remain stable"), Config->Commands[0].Id, 7);
	TestEqual(TEXT("Missing ids are assigned after the current max id"), Config->Commands[1].Id, 8);
	TestEqual(TEXT("Duplicate ids are reassigned uniquely"), Config->Commands[2].Id, 9);
	TestFalse(TEXT("Editing commands invalidates cached compilation"), Config->bCompileSucceeded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCommandDisplayNameHashStabilityTest,
	"CombatForge.Input.Compiler.DisplayNameIgnoredByHash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommandDisplayNameHashStabilityTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;

	FCombatForgeCommand Command;
	Command.Id = 21;
	Command.DisplayName = TEXT("Hadouken");
	Command.CommandString = TEXT("D,DF,F,x");
	Command.InputWindowFrames = 20;
	Command.Priority = 5;

	TArray<FCombatForgeCommand> Commands{ Command };
	const uint32 FirstHash = FCombatForgeCommandCompiler::ComputeSourceHash(Settings, Commands);

	Commands[0].DisplayName = TEXT("Fireball");
	const uint32 SecondHash = FCombatForgeCommandCompiler::ComputeSourceHash(Settings, Commands);

	TestEqual(TEXT("Display name changes do not alter compiler source hash"), SecondHash, FirstHash);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeCommandCompilerLegacyStrictTokenRejectedTest,
	"CombatForge.Input.Compiler.LegacyStrictTokenRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeCommandCompilerLegacyStrictTokenRejectedTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.DefaultInputWindowFrames = 20;

	FCombatForgeCommand Command;
	Command.Id = 22;
	Command.CommandString = TEXT("a,<b");

	TArray<FCombatForgeCommand> Commands{ Command };
	TArray<FCombatForgeCompileMessage> Messages;
	const bool bCompileSucceeded = FCombatForgeCommandCompiler::CompileCommands(Settings, Commands, Messages);

	TestFalse(TEXT("Legacy '<' strict token is rejected by the V2 compiler"), bCompileSucceeded);
	TestTrue(TEXT("Compiler reports a validation error for legacy '<'"), Messages.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputBufferDeterminismTest,
	"CombatForge.Input.Buffer.WraparoundAndExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputBufferDeterminismTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 3;
	Settings.DefaultInputWindowFrames = 20;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, {});

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::X), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Y), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);

	TArray<uint16> Buffered;
	InputBuffer.GetBufferedStates(Buffered);
	TestEqual(TEXT("Ring buffer keeps fixed-size history"), Buffered.Num(), 3);
	TestEqual(TEXT("Newest buffered state stores latest bits"), Buffered[2], 0u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputMugenSequenceTest,
	"CombatForge.Input.Matcher.MugenSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputMugenSequenceTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Plain;
	Plain.Id = 1;
	Plain.CommandString = TEXT("a,b");
	Plain.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Plain });
	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("a,b does not require releasing a before pressing b"), Intents.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputMugenHeldTest,
	"CombatForge.Input.Matcher.MugenHeld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputMugenHeldTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Held;
	Held.Id = 2;
	Held.CommandString = TEXT("/a,b");
	Held.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Held });
	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("/a,b requires a to be held when b is pressed"), Intents.Num(), 1);

	FCombatForgeInputBuffer FailBuffer;
	FailBuffer.Configure(Settings, { Held });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(FailBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("/a,b fails if a is not held at b"), Intents.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputMugenStrictTest,
	"CombatForge.Input.Matcher.MugenStrict",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputMugenStrictTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Strict;
	Strict.Id = 3;
	Strict.CommandString = TEXT("a,>b");
	Strict.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Strict });
	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("a,>b matches when there are no intervening changes"), Intents.Num(), 1);

	FCombatForgeInputBuffer FailBuffer;
	FailBuffer.Configure(Settings, { Strict });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(FailBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::X), Intents);
	CombatForgeInputTestHelpers::TickState(FailBuffer, static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::X) | static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("a,>b fails with an intervening input change"), Intents.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputMugenReleaseAndChargeTest,
	"CombatForge.Input.Matcher.MugenReleaseAndCharge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputMugenReleaseAndChargeTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 64;
	Settings.DefaultInputWindowFrames = 40;

	FCombatForgeCommand Release;
	Release.Id = 4;
	Release.CommandString = TEXT("~a,b");
	Release.InputWindowFrames = 10;

	FCombatForgeCommand Charge;
	Charge.Id = 5;
	Charge.CommandString = TEXT("~30a");
	Charge.InputWindowFrames = 40;
	Charge.Priority = 2;

	FCombatForgeInputBuffer ReleaseBuffer;
	ReleaseBuffer.Configure(Settings, { Release });
	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(ReleaseBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(ReleaseBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(ReleaseBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(ReleaseBuffer, static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("~a,b matches release then button"), Intents.Num(), 1);

	FCombatForgeInputBuffer ChargeBuffer;
	ChargeBuffer.Configure(Settings, { Charge });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(ChargeBuffer, 0, Intents);
	for (int32 Tick = 0; Tick < 30; ++Tick)
	{
		CombatForgeInputTestHelpers::TickState(ChargeBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	}
	CombatForgeInputTestHelpers::TickState(ChargeBuffer, 0, Intents);
	TestEqual(TEXT("~30a matches a charged release"), Intents.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputHeldChargeTest,
	"CombatForge.Input.Matcher.MugenHeldCharge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputHeldChargeTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 64;
	Settings.DefaultInputWindowFrames = 40;

	FCombatForgeCommand HeldCharge;
	HeldCharge.Id = 51;
	HeldCharge.CommandString = TEXT("/30a");
	HeldCharge.InputWindowFrames = 40;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { HeldCharge });

	TArray<const FCombatForgeCommand*> Intents;
	for (int32 Tick = 0; Tick < 29; ++Tick)
	{
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
		TestEqual(TEXT("/30a does not complete before the hold threshold"), Intents.Num(), 0);
	}

	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	TestEqual(TEXT("/30a completes on the threshold tick without requiring a state change"), Intents.Num(), 1);

	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	TestEqual(TEXT("/30a only emits once while the held state remains valid"), Intents.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputHeldMinimumAcrossTokensTest,
	"CombatForge.Input.Matcher.HeldMinimumAcrossTokens",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputHeldMinimumAcrossTokensTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 32;
	Settings.DefaultInputWindowFrames = 20;

	FCombatForgeCommand HeldPair;
	HeldPair.Id = 52;
	HeldPair.CommandString = TEXT("/3a+b");
	HeldPair.InputWindowFrames = 20;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { HeldPair });

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B),
		Intents);
	TestEqual(TEXT("/3a+b does not complete until the newest held token reaches the threshold"), Intents.Num(), 0);

	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B),
		Intents);
	TestEqual(TEXT("/3a+b still waits while the minimum held token age is below the threshold"), Intents.Num(), 0);

	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B),
		Intents);
	TestEqual(TEXT("/3a+b completes once all required tokens satisfy the held threshold"), Intents.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputMugenDirectionalSupersetTest,
	"CombatForge.Input.Matcher.MugenDirectionalSuperset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputMugenDirectionalSupersetTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Command;
	Command.Id = 6;
	Command.CommandString = TEXT("$D,x");
	Command.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Command });

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::X),
		Intents);

	TestEqual(TEXT("$D,x accepts a diagonal down direction"), Intents.Num(), 1);

	FCombatForgeInputBuffer RejectBuffer;
	RejectBuffer.Configure(Settings, { Command });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(RejectBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(RejectBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
	CombatForgeInputTestHelpers::TickState(
		RejectBuffer,
		static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::X),
		Intents);
	TestEqual(TEXT("$D,x rejects forward without down"), Intents.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputExactCardinalDirectionTest,
	"CombatForge.Input.Matcher.ExactCardinalDirections",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputExactCardinalDirectionTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand ForwardAndButton;
	ForwardAndButton.Id = 7;
	ForwardAndButton.CommandString = TEXT("F+a");
	ForwardAndButton.InputWindowFrames = 10;

	FCombatForgeInputBuffer DiagonalRejectBuffer;
	DiagonalRejectBuffer.Configure(Settings, { ForwardAndButton });

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(DiagonalRejectBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(
		DiagonalRejectBuffer,
		CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
		Intents);
	TestEqual(TEXT("F+a rejects diagonal down-forward when exact cardinals are required"), Intents.Num(), 0);

	FCombatForgeInputBuffer ForwardAcceptBuffer;
	ForwardAcceptBuffer.Configure(Settings, { ForwardAndButton });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(ForwardAcceptBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(
		ForwardAcceptBuffer,
		static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
		Intents);
	TestEqual(TEXT("F+a still matches exact forward plus button"), Intents.Num(), 1);

	FCombatForgeCommand DownSuperset;
	DownSuperset.Id = 8;
	DownSuperset.CommandString = TEXT("$D+a");
	DownSuperset.InputWindowFrames = 10;

	FCombatForgeInputBuffer SupersetBuffer;
	SupersetBuffer.Configure(Settings, { DownSuperset });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(SupersetBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(
		SupersetBuffer,
		CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
		Intents);
	TestEqual(TEXT("$D+a still accepts diagonal down-forward"), Intents.Num(), 1);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputSimultaneousButtonsTest,
	"CombatForge.Input.Matcher.SimultaneousButtons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputSimultaneousButtonsTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Simultaneous;
	Simultaneous.Id = 9;
	Simultaneous.CommandString = TEXT("a+b");
	Simultaneous.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Simultaneous });

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B),
		Intents);
	TestEqual(TEXT("a+b matches when both buttons are pressed on the same tick"), Intents.Num(), 1);

	FCombatForgeInputBuffer StaggeredBuffer;
	StaggeredBuffer.Configure(Settings, { Simultaneous });
	Intents.Reset();
	CombatForgeInputTestHelpers::TickState(StaggeredBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(StaggeredBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	CombatForgeInputTestHelpers::TickState(
		StaggeredBuffer,
		0,
		Intents);
	CombatForgeInputTestHelpers::TickState(StaggeredBuffer, static_cast<uint16>(ECombatForgeInputToken::B), Intents);
	TestEqual(TEXT("a+b rejects separated button presses when the first button is no longer held"), Intents.Num(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputDirectionalMotionCoverageTest,
	"CombatForge.Input.Matcher.DirectionalMotionCoverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputDirectionalMotionCoverageTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 32;
	Settings.DefaultInputWindowFrames = 20;

	FCombatForgeCommand QuarterCircleForward;
	QuarterCircleForward.Id = 70;
	QuarterCircleForward.CommandString = TEXT("D,DF,F+a");
	QuarterCircleForward.InputWindowFrames = 12;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { QuarterCircleForward });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Quarter-circle forward matches D,DF,F+a"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { QuarterCircleForward });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Back) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Quarter-circle forward rejects the mirrored back motion"), Intents.Num(), 0);
	}

	FCombatForgeCommand HalfCircleForward;
	HalfCircleForward.Id = 71;
	HalfCircleForward.CommandString = TEXT("B,DB,D,DF,F+a");
	HalfCircleForward.InputWindowFrames = 16;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { HalfCircleForward });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Half-circle forward matches B,DB,D,DF,F+a"), Intents.Num(), 1);
	}

	FCombatForgeCommand FullCircle;
	FullCircle.Id = 72;
	FullCircle.CommandString = TEXT("D,DF,F,UF,U,UB,B,DB,D+a");
	FullCircle.InputWindowFrames = 20;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { FullCircle });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Up), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Down) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Full circle matches a continuous 360 motion"), Intents.Num(), 1);
	}

	FCombatForgeCommand Clockwise;
	Clockwise.Id = 73;
	Clockwise.CommandString = TEXT("U,UF,F,DF,D,DB,B,UB,U+a");
	Clockwise.InputWindowFrames = 20;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Clockwise });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Up), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpBack, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Up) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Clockwise motion matches U,UF,F,DF,D,DB,B,UB,U+a"), Intents.Num(), 1);
	}

	FCombatForgeCommand CounterClockwise;
	CounterClockwise.Id = 74;
	CounterClockwise.CommandString = TEXT("U,UB,B,DB,D,DF,F,UF,U+a");
	CounterClockwise.InputWindowFrames = 20;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { CounterClockwise });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Up), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpForward, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Up) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Counter-clockwise motion matches U,UB,B,DB,D,DF,F,UF,U+a"), Intents.Num(), 1);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputHadokenTest,
	"CombatForge.Input.Matcher.Hadoken",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputHadokenTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Hadoken;
	Hadoken.Id = 62;
	Hadoken.CommandString = TEXT("/D,DF,F+a");
	Hadoken.InputWindowFrames = 10;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Hadoken });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		TestEqual(TEXT("Neutral does not complete Hadoken"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		TestEqual(TEXT("Initial down starts the Hadoken hold guard without completion"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		TestEqual(TEXT("Down-forward alone does not complete Hadoken"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		TestEqual(TEXT("Forward alone does not complete Hadoken"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Hadoken completes on the forward-plus-button tick"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Hadoken });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Hadoken tolerates repeated held ticks between motion steps"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Hadoken });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownBack, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Hadoken tolerates a brief opposite-side down-back wobble before the clean quarter-circle"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Hadoken });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Hadoken tolerates a final down-forward wobble before settling to forward-plus-button"), Intents.Num(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputShoryukenTest,
	"CombatForge.Input.Matcher.Shoryuken",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputShoryukenTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand DragonPunch;
	DragonPunch.Id = 64;
	DragonPunch.CommandString = TEXT("F,D,DF+a");
	DragonPunch.InputWindowFrames = 10;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { DragonPunch });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		TestEqual(TEXT("Initial forward starts Shoryuken without completion"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		TestEqual(TEXT("Down-forward alone does not complete Shoryuken"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		TestEqual(TEXT("Down advances the middle Shoryuken step without completion"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		TestEqual(TEXT("Returning to down-forward keeps deeper Shoryuken progress"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		TestEqual(TEXT("A later forward does not clobber the deeper Shoryuken progress"), Intents.Num(), 0);

		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Shoryuken completes on the down-forward-plus-button tick"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { DragonPunch });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Shoryuken tolerates repeated held ticks during the forward-to-down transition"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { DragonPunch });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Shoryuken completes when the button is pressed directly on the second down-forward"), Intents.Num(), 1);
	}

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { DragonPunch });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::UpForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			CombatForgeInputTestHelpers::DownForward | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Shoryuken tolerates a brief up-forward wobble before the clean forward-down motion"), Intents.Num(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputRestartFromFreshPrefixTest,
	"CombatForge.Input.Matcher.RestartFromFreshPrefix",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputRestartFromFreshPrefixTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 16;
	Settings.DefaultInputWindowFrames = 10;

	FCombatForgeCommand Command;
	Command.Id = 61;
	Command.CommandString = TEXT("a,b");
	Command.InputWindowFrames = 10;

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(Settings, { Command });

	TArray<const FCombatForgeCommand*> Intents;
	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	TestEqual(TEXT("First a starts the sequence without immediate completion"), Intents.Num(), 0);

	CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
	CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::A), Intents);
	TestEqual(TEXT("A fresher a restarts the prefix instead of timing out the command"), Intents.Num(), 0);

	CombatForgeInputTestHelpers::TickState(
		InputBuffer,
		static_cast<uint16>(ECombatForgeInputToken::A) | static_cast<uint16>(ECombatForgeInputToken::B),
		Intents);
	TestEqual(TEXT("a,a,b still completes a,b by restarting from the fresher prefix"), Intents.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputStreetFighterCommandCoverageTest,
	"CombatForge.Input.Matcher.StreetFighterCommandCoverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputStreetFighterCommandCoverageTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputRuntimeSettings Settings;
	Settings.BufferCapacity = 64;
	Settings.DefaultInputWindowFrames = 40;

	FCombatForgeCommand SonicBoom;
	SonicBoom.Id = 80;
	SonicBoom.CommandString = TEXT("~30B,F+a");
	SonicBoom.InputWindowFrames = 40;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { SonicBoom });

		TArray<const FCombatForgeCommand*> Intents;
		for (int32 Tick = 0; Tick < 30; ++Tick)
		{
			CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		}
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::A),
			Intents);
		TestEqual(TEXT("Guile Sonic Boom matches charge back, release, then forward plus punch"), Intents.Num(), 1);
	}

	FCombatForgeCommand SomersaultKick;
	SomersaultKick.Id = 81;
	SomersaultKick.CommandString = TEXT("~30D,U+b");
	SomersaultKick.InputWindowFrames = 40;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { SomersaultKick });

		TArray<const FCombatForgeCommand*> Intents;
		for (int32 Tick = 0; Tick < 30; ++Tick)
		{
			CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		}
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Up) | static_cast<uint16>(ECombatForgeInputToken::B),
			Intents);
		TestEqual(TEXT("Guile Somersault Kick matches charge down, release, then up plus kick"), Intents.Num(), 1);
	}

	FCombatForgeCommand ShinkuHadoken;
	ShinkuHadoken.Id = 82;
	ShinkuHadoken.CommandString = TEXT("D,DF,F,D,DF,F+a+b");
	ShinkuHadoken.InputWindowFrames = 24;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { ShinkuHadoken });

		TArray<const FCombatForgeCommand*> Intents;
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Down), Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, CombatForgeInputTestHelpers::DownForward, Intents);
		CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Forward), Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward)
				| static_cast<uint16>(ECombatForgeInputToken::A)
				| static_cast<uint16>(ECombatForgeInputToken::B),
			Intents);
		TestEqual(TEXT("Ryu ultimate matches double quarter-circle forward plus two buttons"), Intents.Num(), 1);
	}

	FCombatForgeCommand Kikoken;
	Kikoken.Id = 83;
	Kikoken.CommandString = TEXT("~30B,F+x");
	Kikoken.InputWindowFrames = 40;

	{
		FCombatForgeInputBuffer InputBuffer;
		InputBuffer.Configure(Settings, { Kikoken });

		TArray<const FCombatForgeCommand*> Intents;
		for (int32 Tick = 0; Tick < 30; ++Tick)
		{
			CombatForgeInputTestHelpers::TickState(InputBuffer, static_cast<uint16>(ECombatForgeInputToken::Back), Intents);
		}
		CombatForgeInputTestHelpers::TickState(InputBuffer, 0, Intents);
		CombatForgeInputTestHelpers::TickState(
			InputBuffer,
			static_cast<uint16>(ECombatForgeInputToken::Forward) | static_cast<uint16>(ECombatForgeInputToken::X),
			Intents);
		TestEqual(TEXT("Chun-Li Kikoken matches charge back, release, then forward plus punch"), Intents.Num(), 1);
	}

	return true;
}

namespace CombatForgeInputTestHelpers
{
	/** Command input component running in a ticking game world, driven through its real Enhanced Input bindings. */
	struct FCommandInputFixture
	{
		FTestWorldWrapper World;
		AActor* Actor = nullptr;
		UCombatForgeCommandInput* Input = nullptr;
		UEnhancedInputComponent* EnhancedInput = nullptr;
		UInputAction* ActionA = nullptr;
		UInputAction* ActionB = nullptr;
		int32 MatchedCommandCount = 0;

		bool Initialize(TFunctionRef<void(TArray<FCombatForgeCommand>&)> EditCommands = [](TArray<FCombatForgeCommand>&) {})
		{
			if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
			{
				return false;
			}

			FCombatForgeCommand Command;
			Command.Id = 1;
			Command.CommandString = TEXT("a,b");
			Command.InputWindowFrames = 10;

			Actor = World.GetTestWorld()->SpawnActor<AActor>();
			ActionA = NewObject<UInputAction>(Actor);
			ActionB = NewObject<UInputAction>(Actor);
			EnhancedInput = NewObject<UEnhancedInputComponent>(Actor);

			Input = NewObject<UCombatForgeCommandInput>(Actor);
			Input->CommandConfig = NewObject<UCombatForgeCommandConfig>(Input);
			Input->CommandConfig->Commands = { Command };
			EditCommands(Input->CommandConfig->Commands);
			Input->SetInputActionBinding(ActionA, ECombatForgeInputButton::A);
			Input->SetInputActionBinding(ActionB, ECombatForgeInputButton::B);
			Input->BindEnhancedInput(EnhancedInput);
			Input->OnCommand.AddLambda([this](const TArray<const FCombatForgeCommand*>& Commands)
			{
				MatchedCommandCount += Commands.Num();
			});
			Input->RegisterComponent();
			return true;
		}

		void Send(const UInputAction* Action, ETriggerEvent TriggerEvent) const
		{
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : EnhancedInput->GetActionEventBindings())
			{
				if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == TriggerEvent)
				{
					Binding->Execute(FInputActionInstance(Action));
				}
			}
		}

		void TickFrames(int32 FrameCount, float DeltaSeconds = 1.0f / 60.0f)
		{
			for (int32 Frame = 0; Frame < FrameCount; ++Frame)
			{
				World.TickTestWorld(DeltaSeconds);
			}
		}

		TArray<uint16> GetBufferedStates() const
		{
			TArray<uint16> States;
			Input->GetBufferedStates(States);
			return States;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputUnconfiguredTickTest,
	"CombatForge.Input.Buffer.UnconfiguredTick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputUnconfiguredTickTest::RunTest(const FString& Parameters)
{
	FCombatForgeInputBuffer InputBuffer;
	TArray<const FCombatForgeCommand*> Intents;
	TestFalse(TEXT("Ticking before Configure reports no change"),
		InputBuffer.Tick(static_cast<uint16>(ECombatForgeInputToken::A), Intents));
	TestEqual(TEXT("Ticking before Configure matches nothing"), Intents.Num(), 0);
	TestEqual(TEXT("Ticking before Configure does not advance the tick"), InputBuffer.GetCurrentTick(), 0u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputTokenAgeSaturationTest,
	"CombatForge.Input.Buffer.TokenAgeSaturation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputTokenAgeSaturationTest::RunTest(const FString& Parameters)
{
	FCombatForgeCommand HeldCharge;
	HeldCharge.Id = 1;
	HeldCharge.CommandString = TEXT("/30a");

	FCombatForgeCommand ReleaseCharge;
	ReleaseCharge.Id = 2;
	ReleaseCharge.CommandString = TEXT("~30a");

	FCombatForgeInputBuffer InputBuffer;
	InputBuffer.Configure(FCombatForgeInputRuntimeSettings(), { HeldCharge, ReleaseCharge });

	// Just past the int16 limit, so a wrapped age would read as a fresh press.
	const int32 HeldTicks = TNumericLimits<int16>::Max() + 3;
	int32 EmittedWhileHeld = 0;
	TArray<const FCombatForgeCommand*> Intents;
	for (int32 Tick = 0; Tick < HeldTicks; ++Tick)
	{
		InputBuffer.Tick(static_cast<uint16>(ECombatForgeInputToken::A), Intents);
		EmittedWhileHeld += Intents.Num();
	}
	TestEqual(TEXT("A very long hold emits its held command exactly once"), EmittedWhileHeld, 1);

	InputBuffer.Tick(0, Intents);
	if (TestEqual(TEXT("Releasing a very long hold still completes the charge"), Intents.Num(), 1))
	{
		TestEqual(TEXT("The completed command is the release charge"), Intents[0]->Id, 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputCanceledActionTest,
	"CombatForge.Input.Component.CanceledActionClearsBits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputCanceledActionTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FCommandInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Send(Fixture.ActionA, ETriggerEvent::Started);
	Fixture.TickFrames(2);
	TestEqual(TEXT("A started action holds its bit"), Fixture.GetBufferedStates().Last(),
		static_cast<uint16>(ECombatForgeInputToken::A));

	Fixture.Send(Fixture.ActionA, ETriggerEvent::Canceled);
	Fixture.TickFrames(1);
	TestEqual(TEXT("A canceled action clears its bit"), Fixture.GetBufferedStates().Last(), static_cast<uint16>(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputHitStopTest,
	"CombatForge.Input.Component.HitStopPausesCommandWindows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputHitStopTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FCommandInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Send(Fixture.ActionA, ETriggerEvent::Started);
	Fixture.TickFrames(2);
	Fixture.Send(Fixture.ActionA, ETriggerEvent::Completed);
	Fixture.TickFrames(2);
	const int32 StepsBeforeHitStop = Fixture.GetBufferedStates().Num();

	Fixture.Actor->CustomTimeDilation = 0.001f;
	Fixture.TickFrames(40);
	Fixture.Send(Fixture.ActionB, ETriggerEvent::Started);
	Fixture.Send(Fixture.ActionB, ETriggerEvent::Completed);
	Fixture.TickFrames(5);
	TestTrue(TEXT("Input time all but stops with the owner"), Fixture.GetBufferedStates().Num() <= StepsBeforeHitStop + 1);

	Fixture.Actor->CustomTimeDilation = 1.0f;
	Fixture.TickFrames(2);
	TestEqual(TEXT("A tap during hit stop completes a command whose window would have expired in real time"),
		Fixture.MatchedCommandCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputSubStepTapTest,
	"CombatForge.Input.Component.SubStepTapAndHitchClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputSubStepTapTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FCommandInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Send(Fixture.ActionA, ETriggerEvent::Started);
	Fixture.Send(Fixture.ActionA, ETriggerEvent::Completed);
	Fixture.TickFrames(2);
	const TArray<uint16> States = Fixture.GetBufferedStates();
	if (TestEqual(TEXT("Two frames run two steps"), States.Num(), 2))
	{
		TestEqual(TEXT("A tap shorter than one step is seen for one step"), States[0],
			static_cast<uint16>(ECombatForgeInputToken::A));
		TestEqual(TEXT("The tap is released on the next step"), States[1], static_cast<uint16>(0));
	}

	Fixture.TickFrames(1, 0.35f);
	TestTrue(TEXT("A long hitch replays at most four 60 Hz steps"), Fixture.GetBufferedStates().Num() <= 2 + 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeInputLoggerLifetimeTest,
	"CombatForge.Input.Component.LoggerSurvivesGarbageCollection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeInputLoggerLifetimeTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FCommandInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	UCombatForgeInputTextLogger* Logger = NewObject<UCombatForgeInputTextLogger>();
	const TWeakObjectPtr<UCombatForgeInputTextLogger> WeakLogger = Logger;
	Fixture.Input->SetInputLogger(Logger);
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestTrue(TEXT("The component keeps its logger alive"), WeakLogger.IsValid());

	Fixture.Input->SetInputLogger(nullptr);
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestFalse(TEXT("Clearing the logger releases it"), WeakLogger.IsValid());
	return true;
}

namespace CombatForgeInputTestHelpers
{
	/** Action input component running in a ticking game world. X and Y are two attack buttons. */
	struct FActionInputFixture
	{
		FTestWorldWrapper World;
		AActor* Actor = nullptr;
		UCombatForgeActionInput* Input = nullptr;
		UEnhancedInputComponent* EnhancedInput = nullptr;
		UInputAction* ActionX = nullptr;
		UInputAction* ActionY = nullptr;

		bool Initialize()
		{
			if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
			{
				return false;
			}

			Actor = World.GetTestWorld()->SpawnActor<AActor>();
			ActionX = NewObject<UInputAction>(Actor);
			ActionY = NewObject<UInputAction>(Actor);
			EnhancedInput = NewObject<UEnhancedInputComponent>(Actor);
			Input = NewObject<UCombatForgeActionInput>(Actor);
			Input->DefaultBufferFrames = 5;
			Input->SetInputActionBinding(ActionX, CombatForgeTags::CombatForge_Input_Move);
			Input->SetInputActionBinding(ActionY, CombatForgeTags::CombatForge_Input_Look);
			return true;
		}

		/** Bindings may be edited until this point. */
		void Start()
		{
			Input->BindEnhancedInput(EnhancedInput);
			Input->RegisterComponent();
		}

		void Send(const UInputAction* Action, ETriggerEvent TriggerEvent = ETriggerEvent::Started) const
		{
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : EnhancedInput->GetActionEventBindings())
			{
				if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == TriggerEvent)
				{
					Binding->Execute(FInputActionInstance(Action));
				}
			}
		}

		void TickFrames(int32 FrameCount)
		{
			for (int32 Frame = 0; Frame < FrameCount; ++Frame)
			{
				World.TickTestWorld(1.0f / 60.0f);
			}
		}

		/** Pending events as text, oldest first: X, Y, or ? for any other tag. */
		FString Pending() const
		{
			FString Text;
			for (const FCombatForgeInputEvent& Event : Input->GetPendingEvents())
			{
				Text += Event.EventTag == CombatForgeTags::CombatForge_Input_Move ? TEXT("X")
					: Event.EventTag == CombatForgeTags::CombatForge_Input_Look ? TEXT("Y") : TEXT("?");
			}
			return Text;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingOrderTest,
	"CombatForge.Input.Pending.KeepsPressOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingOrderTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Start();
	Fixture.Send(Fixture.ActionX);
	Fixture.Send(Fixture.ActionX);
	Fixture.TickFrames(1);
	Fixture.Send(Fixture.ActionY);
	TestEqual(TEXT("X,X,Y stays in press order"), Fixture.Pending(), FString(TEXT("XXY")));

	Fixture.Input->ConsumePendingEvent(0);
	TestEqual(TEXT("Consuming takes one press and leaves later ones"), Fixture.Pending(), FString(TEXT("XY")));
	Fixture.Input->ConsumePendingEvent(1);
	TestEqual(TEXT("The state machine may take a later press first"), Fixture.Pending(), FString(TEXT("X")));

	Fixture.Input->ClearPendingEvents();
	Fixture.Send(Fixture.ActionX);
	Fixture.Send(Fixture.ActionY);
	Fixture.Send(Fixture.ActionX);
	TestEqual(TEXT("X,Y,X stays in press order"), Fixture.Pending(), FString(TEXT("XYX")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingLifetimeTest,
	"CombatForge.Input.Pending.DefaultAndOverrideLifetime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingLifetimeTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Input->InputActionBindings[1].BufferFrames = 20;
	Fixture.Start();
	Fixture.Send(Fixture.ActionX);
	Fixture.Send(Fixture.ActionY);
	Fixture.TickFrames(4);
	TestEqual(TEXT("Both are pending inside the default lifetime"), Fixture.Pending(), FString(TEXT("XY")));
	Fixture.TickFrames(4);
	TestEqual(TEXT("Only the binding with a longer override outlives the default"), Fixture.Pending(), FString(TEXT("Y")));
	Fixture.TickFrames(16);
	TestEqual(TEXT("The override expires too"), Fixture.Pending(), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingHitStopTest,
	"CombatForge.Input.Pending.HitStopPausesExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingHitStopTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Start();
	Fixture.Send(Fixture.ActionX);
	Fixture.TickFrames(2);
	Fixture.Actor->CustomTimeDilation = 0.001f;
	Fixture.TickFrames(30);
	Fixture.Send(Fixture.ActionY);
	Fixture.Send(Fixture.ActionX);
	Fixture.TickFrames(30);
	TestEqual(TEXT("Presses before and during hit stop stay pending in order"), Fixture.Pending(), FString(TEXT("XYX")));

	Fixture.Actor->CustomTimeDilation = 1.0f;
	Fixture.TickFrames(8);
	TestEqual(TEXT("They expire once time resumes"), Fixture.Pending(), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeGuardInputTest,
	"CombatForge.Input.Action.GuardHoldAndRelease",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeGuardInputTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	const FGameplayTag Guard = CombatForgeTags::CombatForge_Event_GuardStarted;
	constexpr float Grace = 2.0f / 60.0f;
	UCombatForgeActionInput* Input = Fixture.Input;
	Input->SetInputActionBinding(Fixture.ActionX, Guard);
	Input->SetInputActionBinding(Fixture.ActionY, Guard);
	Fixture.Start();
	TestFalse(TEXT("No grace before a press"), Input->IsStartedTagActiveOrRecentlyReleased(Guard, Grace));
	TestTrue(TEXT("A synthetic command is emitted"), Input->TriggerInputAction(Fixture.ActionX));
	TestFalse(TEXT("A synthetic command never latches a hold"), Input->IsStartedTagActive(Guard));
	Fixture.Send(Fixture.ActionX);
	Fixture.TickFrames(8);
	TestTrue(TEXT("A hold outlives the buffered press"), Input->IsStartedTagActive(Guard));
	Fixture.Send(Fixture.ActionY);
	Fixture.Send(Fixture.ActionX, ETriggerEvent::Canceled);
	TestTrue(TEXT("Another binding is still down"), Input->IsStartedTagActive(Guard));
	Fixture.Send(Fixture.ActionY, ETriggerEvent::Completed);
	TestFalse(TEXT("Release clears a hold without a release tag"), Input->IsStartedTagActive(Guard));
	Fixture.Actor->CustomTimeDilation = 0.001f;
	Fixture.TickFrames(30);
	Fixture.Actor->CustomTimeDilation = 1.0f;
	Fixture.TickFrames(2);
	TestTrue(TEXT("Grace includes its final character step"), Input->IsStartedTagActiveOrRecentlyReleased(Guard, Grace));
	Fixture.TickFrames(1);
	TestFalse(TEXT("Grace expires on the next step"), Input->IsStartedTagActiveOrRecentlyReleased(Guard, Grace));
	Fixture.Send(Fixture.ActionX);
	Fixture.Send(Fixture.ActionX, ETriggerEvent::Canceled);
	TestFalse(TEXT("Cancel clears a hold without a cancel tag"), Input->IsStartedTagActive(Guard));
	Fixture.Send(Fixture.ActionY);
	Input->ClearInputActionBindings();
	TestFalse(TEXT("Clearing removes holds and grace"), Input->IsStartedTagActiveOrRecentlyReleased(Guard, Grace));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingReleaseTest,
	"CombatForge.Input.Pending.ReleaseEvents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingReleaseTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Input->InputActionBindings[0].CompletedTag = CombatForgeTags::CombatForge_State_InputWindow;
	Fixture.Input->InputActionBindings[0].CanceledTag = CombatForgeTags::CombatForge_State_TransitionWindow;
	Fixture.Start();
	int32 BroadcastCount = 0;
	Fixture.Input->OnInputEvent.AddLambda([&BroadcastCount](FGameplayTag) { ++BroadcastCount; });

	Fixture.Send(Fixture.ActionX);
	Fixture.Send(Fixture.ActionX, ETriggerEvent::Completed);
	Fixture.Send(Fixture.ActionX, ETriggerEvent::Canceled);
	const TConstArrayView<FCombatForgeInputEvent> Events = Fixture.Input->GetPendingEvents();
	if (TestEqual(TEXT("Press, release and cancel are separate events"), Events.Num(), 3))
	{
		TestTrue(TEXT("Press comes first"), Events[0].EventTag == CombatForgeTags::CombatForge_Input_Move);
		TestTrue(TEXT("Completed sends its own tag"), Events[1].EventTag == CombatForgeTags::CombatForge_State_InputWindow);
		TestTrue(TEXT("Canceled sends its own tag"), Events[2].EventTag == CombatForgeTags::CombatForge_State_TransitionWindow);
	}
	TestEqual(TEXT("Every event is still broadcast immediately"), BroadcastCount, 3);

	Fixture.Input->ClearPendingEvents();
	Fixture.Send(Fixture.ActionY);
	Fixture.Send(Fixture.ActionY, ETriggerEvent::Completed);
	TestEqual(TEXT("A binding without a release tag sends only the press"), Fixture.Pending(), FString(TEXT("Y")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingOverflowTest,
	"CombatForge.Input.Pending.FullBufferDropsOldest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingOverflowTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FActionInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize()))
	{
		return false;
	}

	Fixture.Start();
	Fixture.Send(Fixture.ActionY);
	for (int32 Press = 0; Press < UCombatForgeInputComponent::MaxPendingEvents; ++Press)
	{
		Fixture.Send(Fixture.ActionX);
	}
	TestEqual(TEXT("The buffer stays bounded"), Fixture.Input->GetPendingEvents().Num(), UCombatForgeInputComponent::MaxPendingEvents);
	TestFalse(TEXT("The oldest press is the one dropped"), Fixture.Pending().Contains(TEXT("Y")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgePendingCommandTest,
	"CombatForge.Input.Pending.CommandAlternativesAndLifetime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePendingCommandTest::RunTest(const FString& Parameters)
{
	CombatForgeInputTestHelpers::FCommandInputFixture Fixture;
	if (!TestTrue(TEXT("Fixture initializes"), Fixture.Initialize([](TArray<FCombatForgeCommand>& Commands)
	{
		Commands[0].EventTag = CombatForgeTags::CombatForge_Input_Move;
		FCombatForgeCommand& Single = Commands.AddDefaulted_GetRef();
		Single.Id = 2;
		Single.CommandString = TEXT("b");
		Single.EventTag = CombatForgeTags::CombatForge_Input_Look;
		Single.BufferFrames = 30;
	})))
	{
		return false;
	}

	auto EnterSequence = [&Fixture]()
	{
		for (const UInputAction* Action : { Fixture.ActionA, Fixture.ActionB })
		{
			Fixture.Send(Action, ETriggerEvent::Started);
			Fixture.TickFrames(2);
			Fixture.Send(Action, ETriggerEvent::Completed);
			Fixture.TickFrames(2);
		}
	};

	EnterSequence();
	TConstArrayView<FCombatForgeInputEvent> Events = Fixture.Input->GetPendingEvents();
	if (!TestEqual(TEXT("a,b and b both complete on the same press"), Events.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("The longer sequence is listed first"), Events[0].EventTag == CombatForgeTags::CombatForge_Input_Move);
	const FCombatForgeInputEvent Alternative = Events[1];
	TestTrue(TEXT("The alternative can still be claimed"), Fixture.Input->IsPending(Alternative));
	Fixture.Input->ConsumePendingEvent(0);
	TestFalse(TEXT("A queued alternative cannot claim the same press twice"), Fixture.Input->IsPending(Alternative));
	TestEqual(TEXT("Using one reading of a press discards the other"), Fixture.Input->GetPendingEvents().Num(), 0);

	EnterSequence();
	Fixture.TickFrames(Fixture.Input->DefaultBufferFrames + 2);
	Events = Fixture.Input->GetPendingEvents();
	if (TestEqual(TEXT("Only the command with a longer override is still pending"), Events.Num(), 1))
	{
		TestTrue(TEXT("It is the overriding command"), Events[0].EventTag == CombatForgeTags::CombatForge_Input_Look);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
