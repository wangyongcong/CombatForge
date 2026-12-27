// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeGameplayTags.h"
#include "Components/StateTreeAIComponent.h"
#include "Framework/CombatForgeAICharacter.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgePlayerCharacter.h"
#include "Input/CombatForgeActionInput.h"
#include "InputAction.h"
#include "Misc/AutomationTest.h"
#include "StateTree.h"
#include "StateTree/CombatForgeCharacterAISchema.h"
#include "StateTree/CombatForgeCharacterSchema.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"
#include "StateTreeTask/CombatForgeTaskCrouch.h"
#include "StateTreeTask/CombatForgeTaskProcessEvent.h"
#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeStateTreeInputTest,
	"CombatForge.StateTree.BufferedInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeStateTreeInputTest::RunTest(const FString& Parameters)
{
	UStateTree* Tree = NewObject<UStateTree>();
	UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree);
	Tree->EditorData = Data;
	Data->Schema = NewObject<UCombatForgeCharacterSchema>(Data);
	Data->AddRootState().AddTask<FCombatForgeTaskProcessEvent>();
	FStateTreeCompilerLog Log;
	FStateTreeCompiler Compiler(Log);
	if (!TestTrue(TEXT("Player StateTree compiles"), Compiler.Compile(Tree)))
	{
		return false;
	}

	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgePlayerCharacter* Player = World.GetTestWorld()->SpawnActorDeferred<ACombatForgePlayerCharacter>(
		ACombatForgePlayerCharacter::StaticClass(), FTransform::Identity);
	UCombatForgeActionInput* Input = NewObject<UCombatForgeActionInput>(Player);
	Player->AddInstanceComponent(Input);
	Input->RegisterComponent();
	UStateTreeComponent* Component = Player->GetStateTreeComponent();
	Component->SetStateTree(Tree);
	Player->FinishSpawning(FTransform::Identity);
	if (!TestTrue(TEXT("Player StateTree starts"), Component->IsRunning()))
	{
		return false;
	}

	UCombatForgeCharacterState* State = Player->GetSharedCharacterState();
	FCombatForgeBufferedInputEventHandler Handler;
	Handler.EventTag = CombatForgeTags::CombatForge_Event_GuardStarted;
	State->EventHandlerQueue.RegisterEventHandler(Handler);
	UInputAction* Action = NewObject<UInputAction>();
	Input->SetInputActionBinding(Action, Handler.EventTag);
	Input->TriggerInputAction(Action);
	World.TickTestWorld(1.0f / 60.0f);
	TestTrue(TEXT("Closed window rejects the command"), State->InputBuffer.IsEmpty());
	TestEqual(TEXT("Rejected input stays pending"), Input->GetPendingEvents().Num(), 1);

	State->AddStateTag(CombatForgeTags::CombatForge_State_InputWindow);
	Input->TriggerInputAction(Action);
	if (TestEqual(TEXT("Each press has a pending entry"), Input->GetPendingEvents().Num(), 2))
	{
		const FCombatForgeInputEvent Press = Input->GetPendingEvents().Last();
		World.TickTestWorld(1.0f / 60.0f);
		FGameplayTag Accepted;
		TestTrue(TEXT("Open window accepts the press"), State->InputBuffer.Dequeue(Accepted) && Accepted == Handler.EventTag);
		TestFalse(TEXT("Accepted press is consumed"), Input->IsPending(Press));
		Component->SendStateTreeEvent(Press.EventTag, FConstStructView::Make(Press));
		World.TickTestWorld(1.0f / 60.0f);
		TestTrue(TEXT("Duplicate delivery cannot enqueue it twice"), State->InputBuffer.IsEmpty());
		TestEqual(TEXT("The earlier press remains pending"), Input->GetPendingEvents().Num(), 1);
	}
	State->EventHandlerQueue.UnregisterEventHandler(Handler);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeAIStateTreeTest,
	"CombatForge.StateTree.AIPossession",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeAIStateTreeTest::RunTest(const FString& Parameters)
{
	UStateTree* Tree = NewObject<UStateTree>();
	UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree);
	Tree->EditorData = Data;
	Data->Schema = NewObject<UCombatForgeCharacterAISchema>(Data);
	Data->AddRootState().AddTask<FCombatForgeTaskCrouch>();
	FStateTreeCompilerLog Log;
	FStateTreeCompiler Compiler(Log);
	if (!TestTrue(TEXT("AI StateTree compiles"), Compiler.Compile(Tree)))
	{
		return false;
	}

	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeAICharacter* Pawn = World.GetTestWorld()->SpawnActor<ACombatForgeAICharacter>();
	ACombatForgeAIController* Controller = World.GetTestWorld()->SpawnActorDeferred<ACombatForgeAIController>(
		ACombatForgeAIController::StaticClass(), FTransform::Identity);
	UStateTreeAIComponent* Component = Controller->GetStateTreeComponent();
	Component->SetStartLogicAutomatically(false);
	Component->SetStateTree(Tree);
	Controller->FinishSpawning(FTransform::Identity);
	Controller->Possess(Pawn);
	TestTrue(TEXT("Pawn sees its controller's tree"), Pawn->GetStateTreeComponent() == Component);
	Component->StartLogic();
	TestTrue(TEXT("AI StateTree starts"), Component->IsRunning());
	TestTrue(TEXT("Enter updates the possessed pawn"), Pawn->GetCharacterState().bIsCrouching);
	Component->StopLogic(TEXT("Test finished"));
	TestFalse(TEXT("Exit clears the state"), Pawn->GetCharacterState().bIsCrouching);
	Controller->UnPossess();
	TestNull(TEXT("Unpossessed pawn releases the tree"), Pawn->GetStateTreeComponent());
	return true;
}

#endif
