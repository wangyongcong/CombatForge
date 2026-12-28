// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/StateTreeAIComponent.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeEnemyCharacter.h"
#include "Framework/CombatForgeEnemyState.h"
#include "Misc/AutomationTest.h"
#include "StateTree.h"
#include "StateTree/CombatForgeCharacterAISchema.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeCondition/CombatForgeHysteresisFloatRange.h"
#include "StateTreeEditorData.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeState.h"
#include "StateTreeTask/CombatForgeTaskProcessEvent.h"
#include "StateTreeTaskAI/CombatForgeTaskMaintainTargetRange.h"
#include "StateTreeTaskAI/CombatForgeTaskPatrol.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UStateTree* CompileEnemyTree(TFunctionRef<void(UStateTreeState&)> Configure)
	{
		UStateTree* Tree = NewObject<UStateTree>();
		UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree);
		Tree->EditorData = Data;
		auto* Schema = NewObject<UCombatForgeCharacterAISchema>(Data);
		Data->Schema = Schema;
		FClassProperty* StateClass = CastFieldChecked<FClassProperty>(Schema->GetClass()->FindPropertyByName(TEXT("CharacterStateClass")));
		StateClass->SetObjectPropertyValue_InContainer(Schema, UCombatForgeEnemyState::StaticClass());
		FEditPropertyChain Chain;
		Chain.AddHead(StateClass);
		FPropertyChangedEvent Change(StateClass);
		FPropertyChangedChainEvent Event(Chain, Change);
		Schema->PostEditChangeChainProperty(Event);

		Configure(Data->AddRootState());
		FStateTreeCompilerLog Log;
		FStateTreeCompiler Compiler(Log);
		if (!Compiler.Compile(Tree))
		{
			Log.DumpToLog(LogTemp);
			return nullptr;
		}
		return Tree;
	}

	void SetEnemyContext(FStateTreeExecutionContext& Context, ACombatForgeEnemyCharacter* Enemy, ACombatForgeAIController* Controller)
	{
		Context.SetContextDataByName(TEXT("Actor"), FStateTreeDataView(Enemy));
		Context.SetContextDataByName(TEXT("AIController"), FStateTreeDataView(Controller));
		Context.SetContextDataByName(TEXT("CharacterState"), FStateTreeDataView(Enemy->GetEnemyState()));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeHysteresisTest,
	"CombatForge.StateTree.AI.Hysteresis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeHysteresisTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game))
	{
		return false;
	}
	auto* Controller = World.GetTestWorld()->SpawnActor<ACombatForgeAIController>();
	auto* Enemy = World.GetTestWorld()->SpawnActor<ACombatForgeEnemyCharacter>();
	auto* Other = World.GetTestWorld()->SpawnActor<ACombatForgeEnemyCharacter>(FVector(500, 0, 0), FRotator::ZeroRotator);
	for (bool bInvert : { false, true })
	{
		UStateTree* Tree = CompileEnemyTree([bInvert](UStateTreeState& Root)
		{
			UStateTreeState& Pass = Root.AddChildState(TEXT("Pass"));
			auto& Range = Pass.AddEnterCondition<FCombatForgeHysteresisFloatRange>();
			Range.GetInstanceData().bNotInRange = bInvert;
			auto* Data = Root.GetTypedOuter<UStateTreeEditorData>();
			const FGuid StateID = Data->FindContextData(UCombatForgeEnemyState::StaticClass(), TEXT("CharacterState")).ID;
			Data->AddPropertyBinding(FPropertyBindingPath(StateID, TEXT("FloorDistance")), FPropertyBindingPath(Range.ID, TEXT("Value")));
			Pass.AddTask<FCombatForgeTaskProcessEvent>();
			Root.AddChildState(TEXT("Fail")).AddTask<FCombatForgeTaskProcessEvent>();
			Root.AddTransition(EStateTreeTransitionTrigger::OnTick, EStateTreeTransitionType::GotoState, &Root);
		});
		if (!TestNotNull(TEXT("Range condition compiles"), Tree))
		{
			return false;
		}

		FStateTreeInstanceData FirstData, OtherData;
		FStateTreeExecutionContext First(*Enemy, *Tree, FirstData);
		FStateTreeExecutionContext Second(*Other, *Tree, OtherData);
		SetEnemyContext(First, Enemy, Controller);
		SetEnemyContext(Second, Other, Controller);
		Enemy->GetEnemyState()->FloorDistance = 750;
		First.Start();
		auto Expect = [this, bInvert](const TCHAR* Label, FStateTreeExecutionContext& Context, bool bInRange)
		{
			TestTrue(Label, Context.GetActiveStateNames().Contains(FName(bInRange != bInvert ? TEXT("Pass") : TEXT("Fail"))));
		};
		auto Sample = [&](const TCHAR* Label, float Value, bool bInRange)
		{
			Enemy->GetEnemyState()->FloorDistance = Value;
			First.Tick(1.0f / 60.0f);
			Expect(Label, First, bInRange);
		};
		Expect(TEXT("Outer tolerance cannot enter"), First, false);
		Sample(TEXT("Enter at upper bound"), 700, true);
		Other->GetEnemyState()->FloorDistance = 750;
		Second.Start();
		Expect(TEXT("Second enemy starts outside"), Second, false);
		Sample(TEXT("Stay at upper tolerance"), 800, true);
		Sample(TEXT("Exit above tolerance"), 801, false);
		Sample(TEXT("Lower tolerance cannot re-enter"), 300, false);
		Sample(TEXT("Enter at lower bound"), 350, true);
		Sample(TEXT("Stay at lower tolerance"), 250, true);
		Sample(TEXT("Exit below tolerance"), 249, false);
		Sample(TEXT("Re-enter the band"), 500, true);
		First.Stop();
		Enemy->GetEnemyState()->FloorDistance = 300;
		First.Start();
		Expect(TEXT("Restart clears history"), First, false);
		First.Stop();
		Second.Stop();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeAITaskExitTest,
	"CombatForge.StateTree.AI.TaskExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeAITaskExitTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}
	UStateTree* Range = CompileEnemyTree([](UStateTreeState& Root)
	{
		Root.AddTask<FCombatForgeTaskMaintainTargetRange>();
		Root.AddTransition(EStateTreeTransitionTrigger::OnStateFailed, EStateTreeTransitionType::Failed);
	});
	UStateTree* Patrol = CompileEnemyTree([](UStateTreeState& Root)
	{
		Root.AddTask<FCombatForgeTaskPatrol>();
		Root.AddTransition(EStateTreeTransitionTrigger::OnStateFailed, EStateTreeTransitionType::Failed);
	});
	if (!TestNotNull(TEXT("Range task compiles"), Range) || !TestNotNull(TEXT("Patrol compiles"), Patrol))
	{
		return false;
	}

	auto* Enemy = World.GetTestWorld()->SpawnActor<ACombatForgeEnemyCharacter>();
	auto* Controller = World.GetTestWorld()->SpawnActorDeferred<ACombatForgeAIController>(
		ACombatForgeAIController::StaticClass(), FTransform::Identity);
	Controller->GetStateTreeComponent()->SetStartLogicAutomatically(false);
	Controller->GetStateTreeComponent()->SetStateTree(Range);
	Controller->FinishSpawning(FTransform::Identity);
	FStateTreeInstanceData Data;
	FStateTreeExecutionContext Context(*Enemy, *Range, Data);
	SetEnemyContext(Context, Enemy, Controller);
	TestEqual(TEXT("Range task enters"), Context.Start(), EStateTreeRunStatus::Running);
	Enemy->GetEnemyState()->MoveInputScale = 0.5f;
	TestEqual(TEXT("Missing target ends range task"), Context.Tick(1.0f / 60.0f), EStateTreeRunStatus::Failed);
	Context.Stop();
	TestEqual(TEXT("Range exit resets movement input"), Enemy->GetEnemyState()->MoveInputScale, 1.0f);

	TestFalse(TEXT("Patrol does not tick"), FCombatForgeTaskPatrol().bShouldCallTick);
	TestNull(TEXT("Patrol has no pawn controller"), Enemy->GetController());
	FStateTreeInstanceData PatrolData;
	FStateTreeExecutionContext PatrolContext(*Enemy, *Patrol, PatrolData);
	SetEnemyContext(PatrolContext, Enemy, Controller);
	PatrolContext.Start();
	TestEqual(TEXT("Unpossessed enemy fails patrol safely"), PatrolContext.Tick(1.0f / 60.0f), EStateTreeRunStatus::Failed);
	PatrolContext.Stop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeMaintainRangeTest,
	"CombatForge.StateTree.AI.MaintainTargetRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMaintainRangeTest::RunTest(const FString& Parameters)
{
	FCombatForgeTaskMaintainTargetRangeInstanceData Data;
	Data.MinDistance = 300;
	Data.MaxDistance = 600;
	Data.ForwardInputSpeed = 0.8f;
	Data.BackwardInputSpeed = 0.6f;
	Data.ForwardAcceleration = 0.5f;
	Data.BackwardAcceleration = 1.0f;
	Data.bScaleBackwardSpeedByDistance = false;
	float Goal;
	TestEqual(TEXT("Approach uses forward ramp"), Data.CalculateMoveInputScale(750, Goal), 0.4f);
	TestEqual(TEXT("Approach aims at far edge"), Goal, 600.0f);
	TestEqual(TEXT("Unscaled retreat"), Data.CalculateMoveInputScale(150, Goal), 0.6f);
	TestEqual(TEXT("Retreat aims at near edge"), Goal, 300.0f);
	Data.bScaleForwardSpeedByDistance = false;
	Data.bScaleBackwardSpeedByDistance = true;
	TestEqual(TEXT("Unscaled approach"), Data.CalculateMoveInputScale(750, Goal), 0.8f);
	TestEqual(TEXT("Retreat uses backward ramp"), Data.CalculateMoveInputScale(150, Goal), 0.3f);
	Swap(Data.MinDistance, Data.MaxDistance);
	for (float Distance : { 300.0f, 450.0f, 600.0f })
	{
		TestEqual(TEXT("Hold within reversed bounds"), Data.CalculateMoveInputScale(Distance, Goal), 0.0f);
		TestEqual(TEXT("No displacement inside band"), Goal, Distance);
	}
	Data.BackwardAcceleration = 0;
	Data.MaxInputSpeed = 0.5f;
	TestEqual(TEXT("Zero ramp uses capped speed"), Data.CalculateMoveInputScale(0, Goal), 0.5f);
	TestEqual(TEXT("Overlapping actors retreat to near edge"), Goal, 300.0f);
	return true;
}

#endif
