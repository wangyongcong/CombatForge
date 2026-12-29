// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "AIController.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "Framework/CombatForgeAICharacter.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeEnemyCharacter.h"
#include "Framework/CombatForgePlayerCharacter.h"
#include "Framework/CombatForgeTargetSensorComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/CombatForgeActionInput.h"
#include "InputAction.h"
#include "Misc/AutomationTest.h"
#include "Serialization/ObjectReader.h"
#include "Serialization/ObjectWriter.h"
#include "StateTree.h"
#include "StateTree/CombatForgeCharacterAISchema.h"
#include "StateTree/CombatForgeCharacterSchema.h"
#include "StateTree/CombatForgeCharacterStateTree.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"
#include "StateTreeTask/CombatForgeTaskConfigureState.h"
#include "StateTreeTask/CombatForgeTaskCrouch.h"
#include "StateTreeTask/CombatForgeTaskFaceTarget.h"
#include "StateTreeTask/CombatForgeTaskFall.h"
#include "StateTreeTask/CombatForgeTaskJump.h"
#include "StateTreeTask/CombatForgeTaskLook.h"
#include "StateTreeTask/CombatForgeTaskPlayMontage.h"
#include "StateTreeTask/CombatForgeTaskTraceTarget.h"
#include "StateTreeTask/CombatForgeTaskProcessEvent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/CombatForgeSpawnerTestTypes.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeMovementSectorTest,
	"CombatForge.StateTree.MovementSector",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMovementSectorTest::RunTest(const FString& Parameters)
{
	using EDirection = EStrafeDirectionType;
	const auto Sector = ACombatForgeCharacter::ClassifyStrafeDirection;
	TestEqual(TEXT("Back starts at the right boundary"), Sector(157.5f), EDirection::BACK);
	TestEqual(TEXT("Back starts at the left boundary"), Sector(-157.5f), EDirection::BACK);
	TestEqual(TEXT("Just outside back on the right"), Sector(157.49f), EDirection::BACK_RIGHT);
	TestEqual(TEXT("Just outside back on the left"), Sector(-157.49f), EDirection::BACK_LEFT);
	TestEqual(TEXT("Wrapped rear angle"), Sector(-180.f), EDirection::BACK);
	TestEqual(TEXT("Forward"), Sector(0.f), EDirection::FORWARD);
	return true;
}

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
	auto& Task = Data->AddRootState().AddTask<FCombatForgeTaskProcessEvent>().GetNode();
	FCombatForgeBufferedInputEventHandler Handler;
	Handler.EventTag = CombatForgeTags::CombatForge_Event_GuardStarted;
	const auto* Handlers = CastFieldChecked<FArrayProperty>(Task.StaticStruct()->FindPropertyByName(TEXT("EventHandlers")));
	Handlers->ContainerPtrToValuePtr<TArray<FInstancedStruct>>(&Task)->Add(FInstancedStruct::Make(Handler));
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
	Component->StopLogic(TEXT("Leave input state"));
	const FStateTreeSharedEvent Event(Handler.EventTag, {}, NAME_None);
	bool bConsumed = false;
	TestFalse(TEXT("Exit unregisters the task handler"), State->EventHandlerQueue.ProcessEvent(Player, Event, bConsumed));
	Component->StartLogic();
	TestTrue(TEXT("Re-entry registers the handler again"), State->EventHandlerQueue.ProcessEvent(Player, Event, bConsumed) && bConsumed);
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
	UCharacterMovementComponent* Movement = Pawn->GetCharacterMovement();
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(50.0f);
	Pawn->GaitSettings.bEnabled = true;
	Pawn->ResolveMaxWalkSpeed();
	const float StandingHeight = Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	auto AddBox = [&World](float Z)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(World.GetTestWorld()->SpawnActor<AActor>());
		Box->SetBoxExtent(FVector(200, 200, 10));
		Box->SetWorldLocation(FVector(0, 0, Z));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->RegisterComponent();
		return Box;
	};
	AddBox(-StandingHeight - 12);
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
	TestTrue(TEXT("Enter requests crouch without predicting stance"), Movement->bWantsToCrouch && !Pawn->GetCharacterState().bIsCrouching);
	auto Tick = [&World]() { World.TickTestWorld(1.0f / 60.0f); };
	Tick();
	TestTrue(TEXT("Crouch follows the capsule"), Pawn->bIsCrouched && Pawn->GetCharacterState().bIsCrouching);
	UBoxComponent* Beam = AddBox(140 - StandingHeight);
	Component->StopLogic(TEXT("Stand under beam"));
	Tick();
	Pawn->GetSharedCharacterState()->UpdateMovementInput(FVector2D(0, 1), 0);
	Pawn->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
	TestTrue(TEXT("Blocked stand rejects sprint and stays crouched"), !Movement->bWantsToCrouch && Pawn->bIsCrouched
		&& Pawn->GetCharacterState().bIsCrouching && !Pawn->GetCharacterState().bIsSprinting);
	TestEqual(TEXT("Short capsule under beam"), Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), 50.0f);
	TestEqual(TEXT("Crouched speed under beam"), Movement->GetMaxSpeed(), Pawn->GaitSettings.CrouchSpeed);
	Beam->DestroyComponent();
	Tick();
	TestFalse(TEXT("Stand retries after clearance"), Pawn->bIsCrouched || Pawn->GetCharacterState().bIsCrouching);
	TestEqual(TEXT("Full capsule restored"), Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), StandingHeight);
	TestEqual(TEXT("Standing cap restored"), Movement->GetMaxSpeed(), Movement->MaxWalkSpeed);
	Controller->UnPossess();
	TestNull(TEXT("Unpossessed pawn releases the tree"), Pawn->GetStateTreeComponent());
	return true;
}

namespace
{
	struct FPlayerTreeFixture
	{
		FTestWorldWrapper World;
		ACombatForgePlayerCharacter* Player = nullptr;
		UStateTreeComponent* Component = nullptr;

		bool Initialize()
		{
			if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
			{
				return false;
			}
			Player = World.GetTestWorld()->SpawnActorDeferred<ACombatForgePlayerCharacter>(
				ACombatForgePlayerCharacter::StaticClass(), FTransform::Identity);
			Component = Player->GetStateTreeComponent();
			Component->SetStartLogicAutomatically(false);
			Player->FinishSpawning(FTransform::Identity);
			return true;
		}

		bool Start(TFunctionRef<void(UStateTreeState&)> Configure)
		{
			UStateTree* Tree = NewObject<UStateTree>();
			UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree);
			Tree->EditorData = Data;
			Data->Schema = NewObject<UCombatForgeCharacterSchema>(Data);
			Configure(Data->AddRootState());
			FStateTreeCompilerLog Log;
			FStateTreeCompiler Compiler(Log);
			if (!Compiler.Compile(Tree))
			{
				Log.DumpToLog(LogTemp);
				return false;
			}
			Component->SetStateTree(Tree);
			Component->StartLogic();
			return Component->IsRunning();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeSensorOverlapTest, "CombatForge.Targeting.ComponentOverlap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeSensorOverlapTest::RunTest(const FString& Parameters)
{
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	UWorld* World = Fixture.World.GetTestWorld();
	auto* Sensor = Fixture.Player->GetTargetSensorComponent();
	Sensor->SetSphereRadius(1000);
	Sensor->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sensor->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sensor->EnableSensor();
	FActorSpawnParameters Spawn;
	Spawn.Name = TEXT("TargetZ");
	auto* Target = World->SpawnActor<ACombatForgeCharacter>(FVector(300, 0, 0), FRotator::ZeroRotator, Spawn);
	auto* Extra = NewObject<UBoxComponent>(Target);
	Extra->SetupAttachment(Target->GetRootComponent());
	Extra->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Extra->SetGenerateOverlapEvents(true);
	Extra->SetCollisionObjectType(ECC_Pawn);
	Extra->SetCollisionResponseToAllChannels(ECR_Overlap);
	Extra->RegisterComponent();
	Sensor->UpdateOverlaps();
	Spawn.Name = TEXT("TargetA");
	auto* Other = World->SpawnActor<ACombatForgeCharacter>(FVector(-300, 0, 0), FRotator::ZeroRotator, Spawn);
	TArray<AActor*> Candidates;
	Sensor->GetValidCandidates(Candidates);
	TestTrue(TEXT("Unique, name-ordered targets"), Candidates.Num() == 2 && Candidates[0] == Other && Candidates[1] == Target);
	TestTrue(TEXT("Both primitives overlap"), Sensor->IsOverlappingComponent(Extra)
		&& Sensor->IsOverlappingComponent(Target->GetCapsuleComponent()));
	Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Capsule remains"), Sensor->IsValidCandidate(Target));
	Extra->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sensor->DisableSensor();
	Sensor->EnableSensor();
	TestTrue(TEXT("Refresh restores both overlaps"), Sensor->IsOverlappingComponent(Extra)
		&& Sensor->IsOverlappingComponent(Target->GetCapsuleComponent()));
	Target->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Extra component remains after refresh"), Sensor->IsValidCandidate(Target));
	Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TestFalse(TEXT("Last exit removes target"), Sensor->IsValidCandidate(Target));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgePatrolPathTest, "CombatForge.AI.PatrolPathPersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgePatrolPathTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game))
	{
		return false;
	}
	auto* Enemy = World.GetTestWorld()->SpawnActor<ACombatForgeEnemyCharacter>();
	auto* Path = World.GetTestWorld()->SpawnActor<AActor>();
	Enemy->SetPatrolPathActor(Path);
	TArray<uint8> Data;
	FObjectWriter Writer(Data);
	Writer.SetIsPersistent(true);
	Enemy->SerializeScriptProperties(Writer);
	Enemy->SetPatrolPathActor(nullptr);
	FObjectReader Reader(Data);
	Reader.SetIsPersistent(true);
	Enemy->SerializeScriptProperties(Reader);
	TestEqual(TEXT("Persistent properties restore the patrol path"), Enemy->GetPatrolPathActor(), Path);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeStateTreeExitTest,
	"CombatForge.StateTree.StateExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeStateTreeExitTest::RunTest(const FString& Parameters)
{
	using namespace CombatForgeTags;
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	UCombatForgeCharacterState* State = Fixture.Player->GetSharedCharacterState();
	State->AddStateTag(CombatForge_State_TransitionWindow);
	if (!TestTrue(TEXT("Tracing state starts"), Fixture.Start([](UStateTreeState& Root)
	{
		UStateTreeState& Trace = Root.AddChildState(TEXT("Trace"));
		UStateTreeState& Next = Root.AddChildState(TEXT("Next"));
		Trace.Tag = CombatForge_State_InputWindow;
		Next.Tag = CombatForge_State_TransitionWindow;
		Trace.AddTask<FCombatForgeTaskConfigureState>();
		Trace.AddTask<FCombatForgeTaskTraceTarget>();
		Trace.AddTransition(EStateTreeTransitionTrigger::OnEvent, CombatForge_Event_Jump, EStateTreeTransitionType::GotoState, &Next);
		Next.AddTask<FCombatForgeTaskConfigureState>();
		Next.AddTask<FCombatForgeTaskProcessEvent>();
	})))
	{
		return false;
	}

	UCombatForgeTargetSensorComponent* Sensor = Fixture.Player->GetTargetSensorComponent();
	TestTrue(TEXT("Entry enables the sensor"), Sensor->IsSensorEnabled());
	TestTrue(TEXT("Entry adds the source tag"), State->HasStateTag(CombatForge_State_InputWindow));
	Fixture.Component->SendStateTreeEvent(CombatForge_Event_Jump);
	Fixture.World.TickTestWorld(1.0f / 60.0f);
	TestFalse(TEXT("Exit releases the source tag"), State->HasStateTag(CombatForge_State_InputWindow));
	TestFalse(TEXT("Exit disables the sensor"), Sensor->IsSensorEnabled());
	State->RemoveStateTag(CombatForge_State_TransitionWindow);
	TestTrue(TEXT("Destination retains its own tag"), State->HasStateTag(CombatForge_State_TransitionWindow));
	Fixture.Component->StopLogic(TEXT("Test finished"));
	TestFalse(TEXT("Stopping releases the last tag owner"), State->HasStateTag(CombatForge_State_TransitionWindow));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeStateTreeFacingTest,
	"CombatForge.StateTree.FacingAndLook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeStateTreeFacingTest::RunTest(const FString& Parameters)
{
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	UWorld* World = Fixture.World.GetTestWorld();
	AAIController* Controller = World->SpawnActor<AAIController>();
	Controller->Possess(Fixture.Player);
	Controller->SetActorTickEnabled(false);
	AActor* Locked = World->SpawnActor<ACombatForgeCharacter>(FVector(500, 0, 0), FRotator::ZeroRotator);
	AActor* Explicit = World->SpawnActor<ACombatForgeCharacter>(FVector(0, 500, 0), FRotator::ZeroRotator);
	UCombatForgeCharacterState* State = Fixture.Player->GetSharedCharacterState();
	State->LockedOnTarget = Locked;
	State->bIsLockedOn = true;
	Fixture.Player->SetOwner(Explicit);
	if (!TestTrue(TEXT("Facing tree starts"), Fixture.Start([](UStateTreeState& Root)
	{
		auto& Facing = Root.AddTask<FCombatForgeTaskFaceTarget>();
		Facing.GetInstanceData().FacingTurnSpeed = 7200.0f;
		UStateTreeEditorData* Data = Root.GetTypedOuter<UStateTreeEditorData>();
		const FGuid CharacterID = Data->FindContextData(ACombatForgeCharacter::StaticClass(), TEXT("Character")).ID;
		Data->AddPropertyBinding(FPropertyBindingPath(CharacterID, TEXT("Owner")), FPropertyBindingPath(Facing.ID, TEXT("TargetActor")));
		Root.AddTask<FCombatForgeTaskLook>().GetNode().LockOnCameraPitch = 30.0f;
	})))
	{
		return false;
	}

	Fixture.World.TickTestWorld(1.0f / 60.0f);
	TestEqual(TEXT("Face the explicit actor"), Fixture.Player->GetActorRotation().Yaw, 90.0, 0.1);
	TestTrue(TEXT("Facing leaves lock-on unchanged"), State->LockedOnTarget == Locked);
	TestEqual(TEXT("Camera turns six degrees per step"), Controller->GetControlRotation().Pitch, 6.0, 0.1);
	Explicit->SetActorLocation(FVector(0, -500, 0));
	for (int32 Step = 0; Step < 6; ++Step)
	{
		Fixture.World.TickTestWorld(1.0f / 60.0f);
	}
	TestEqual(TEXT("Facing follows the moving actor"), Fixture.Player->GetActorRotation().Yaw, -90.0, 0.1);
	TestEqual(TEXT("Pitch stops at the authored angle"), Controller->GetControlRotation().Pitch, 30.0, 0.1);
	Fixture.Player->SetOwner(nullptr);
	Fixture.World.TickTestWorld(1.0f / 60.0f);
	Fixture.World.TickTestWorld(1.0f / 60.0f);
	TestEqual(TEXT("Empty binding falls back to lock-on"), Fixture.Player->GetActorRotation().Yaw, 0.0, 0.1);
	TestTrue(TEXT("Facing stays active until exit"), State->FacingRequest.bActive);
	Fixture.Component->StopLogic(TEXT("Test finished"));
	TestFalse(TEXT("Exit releases facing"), State->FacingRequest.bActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeStateTreeMontageTest,
	"CombatForge.StateTree.MontageExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeStateTreeMontageTest::RunTest(const FString& Parameters)
{
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Engine/EngineMeshes/SkeletalCube.SkeletalCube"));
	if (!TestNotNull(TEXT("Engine test mesh"), Mesh))
	{
		return false;
	}
	Fixture.Player->GetMesh()->SetSkeletalMesh(Mesh);
	Fixture.Player->GetMesh()->SetAnimInstanceClass(UAnimInstance::StaticClass());
	UAnimInstance* Anim = Fixture.Player->GetMesh()->GetAnimInstance();
	UAnimSequence* Sequence = NewObject<UAnimSequence>();
	Sequence->SetSkeleton(Mesh->GetSkeleton());
	IAnimationDataController& Controller = Sequence->GetController();
	Controller.OpenBracket(FText::FromString(TEXT("Test montage")), false);
	Controller.InitializeModel();
	Controller.SetNumberOfFrames(FFrameNumber(30), false);
	Controller.CloseBracket(false);
	Sequence->WaitOnExistingCompression();
	UAnimMontage* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"));
	if (!TestNotNull(TEXT("Animation instance"), Anim) || !TestNotNull(TEXT("Transient montage"), Montage))
	{
		return false;
	}
	for (bool bStop : {false, true})
	{
		if (!TestTrue(TEXT("Montage tree starts"), Fixture.Start([Montage, bStop](UStateTreeState& Root)
		{
			auto& Task = Root.AddTask<FCombatForgeTaskPlayMontage>();
			Task.GetInstanceData().Montage = Montage;
			Task.GetNode().bStopMontageOnExit = bStop;
			Task.GetNode().ExitBlendOutTime = 0.0f;
		})))
		{
			return false;
		}
		TestTrue(TEXT("Entry plays the montage"), Anim->Montage_IsPlaying(Montage));
		Fixture.Component->StopLogic(TEXT("Test finished"));
		TestEqual(TEXT("Exit honors the stop setting"), Anim->Montage_IsActive(Montage), !bStop);
		Anim->Montage_Stop(0.0f, Montage);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeMovementSnapshotTest,
	"CombatForge.StateTree.MovementSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeMovementSnapshotTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Pawn = World.GetTestWorld()->SpawnActor<ACombatForgeCharacter>();
	UCharacterMovementComponent* Movement = Pawn->GetCharacterMovement();
	Movement->bRunPhysicsWithNoController = true;
	Movement->bOrientRotationToMovement = false;
	Pawn->SetActorRotation(FRotator(0, 90, 0));
	Pawn->GaitSettings.bEnabled = true;
	UBoxComponent* Floor = NewObject<UBoxComponent>(World.GetTestWorld()->SpawnActor<AActor>());
	Floor->SetBoxExtent(FVector(500, 500, 10));
	Floor->SetWorldLocation(FVector(0, 0, -Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 12));
	Floor->SetCollisionProfileName(TEXT("BlockAll"));
	Floor->RegisterComponent();
	Movement->SetMovementMode(MOVE_Walking);

	FCombatForgeCharacterAnimState Snapshot;
	auto Tick = [&]()
	{
		World.TickTestWorld(1.0f / 60.0f);
		Pawn->GetSharedCharacterState()->UpdateAnimState(Snapshot);
		TestTrue(TEXT("Velocity copied"), Snapshot.Velocity.Equals(Movement->Velocity));
		TestTrue(TEXT("Acceleration copied"), Snapshot.Acceleration.Equals(Movement->GetCurrentAcceleration()));
		TestEqual(TEXT("Ground state copied"), Snapshot.bIsGrounded, Movement->IsMovingOnGround());
		TestTrue(TEXT("Planar speed copied"), FMath::IsNearlyEqual(double(Snapshot.PlanarSpeedCmPerSecond), Movement->Velocity.Size2D(), 0.001));
	};
	Tick();
	TestTrue(TEXT("Idle on floor"), Snapshot.bIsGrounded && Snapshot.HorizontalSpeed == 0);
	Pawn->GetSharedCharacterState()->UpdateMovementInput(FVector2D(0, 1), 0);
	Pawn->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
	for (int32 Frame = 0; Frame < 25; ++Frame)
	{
		Pawn->AddMovementInput(FVector::ForwardVector, 1.0f, true);
		Tick();
	}
	TestTrue(TEXT("Physical speed exceeds normalized range"), Snapshot.HorizontalSpeed == 1.0f
		&& Snapshot.PlanarSpeedCmPerSecond == 540.0f && Snapshot.ApprovedGait == ECombatForgeGait::Sprint);
	TestTrue(TEXT("Travel is left of facing"), Snapshot.LocalVelocity.Equals(FVector2D(0, -540), 0.001)
		&& FMath::IsNearlyEqual(Snapshot.FacingYaw, 90.0f));
	Tick();
	TestTrue(TEXT("Braking with no acceleration"), Snapshot.Acceleration.IsNearlyZero()
		&& Snapshot.PlanarSpeedCmPerSecond > 0 && Snapshot.PlanarSpeedCmPerSecond < 540);
	Floor->DestroyComponent();
	Movement->SetMovementMode(MOVE_Falling);
	Tick();
	TestTrue(TEXT("Falling"), Snapshot.bIsFalling && Snapshot.bIsInAir && !Snapshot.bIsGrounded && Snapshot.Velocity.Z < 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeGaitTest,
	"CombatForge.StateTree.Gait",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeGaitTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	if (!World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgeCharacter* Player = World.GetTestWorld()->SpawnActorDeferred<ACombatForgePlayerCharacter>(
		ACombatForgePlayerCharacter::StaticClass(), FTransform::Identity);
	Player->GetStateTreeComponent()->SetStartLogicAutomatically(false);
	Player->FinishSpawning(FTransform::Identity);
	ACombatForgeCharacter* AI = World.GetTestWorld()->SpawnActor<ACombatForgeAICharacter>(FVector(300, 0, 0), FRotator::ZeroRotator);
	for (ACombatForgeCharacter* Character : {Player, AI})
	{
		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
		const FGameplayAttribute Speed = UCombatForgeAttributeSet::GetWalkSpeedAttribute();
		ASC->SetNumericAttributeBase(Speed, 400.0f);
		const float LegacyCrouch = Movement->MaxWalkSpeedCrouched;
		Character->GetSharedCharacterState()->UpdateMovementInput(FVector2D(0, 1), 0);
		Character->ApplyGaitRequest(ECombatForgeGait::Walk, true);
		TestEqual(TEXT("Legacy run"), Movement->MaxWalkSpeed, 400.0f);
		TestEqual(TEXT("Legacy crouch"), Movement->MaxWalkSpeedCrouched, LegacyCrouch);

		Character->GaitSettings.bEnabled = true;
		Character->GaitSettings.WalkSpeed = 160.0f;
		Character->ApplyGaitRequest(ECombatForgeGait::Walk, true);
		TestEqual(TEXT("Authored walk"), Movement->MaxWalkSpeed, 160.0f);
		Character->ApplyGaitRequest(ECombatForgeGait::Sprint, false);
		TestEqual(TEXT("Task can reject sprint"), Movement->MaxWalkSpeed, 400.0f);
		Character->GetSharedCharacterState()->UpdateMovementInput(FVector2D(0, -1), 0);
		Character->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
		TestFalse(TEXT("Backward input rejects sprint"), Character->GetCharacterState().bIsSprinting);
		Character->GetSharedCharacterState()->UpdateMovementInput(FVector2D(0, 1), 0);
		Character->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
		TestEqual(TEXT("Sprint"), Movement->MaxWalkSpeed, 540.0f);
		TestEqual(TEXT("Crouch cap"), Movement->MaxWalkSpeedCrouched, 130.0f);

		UGameplayEffect* SpeedEffect = NewObject<UGameplayEffect>();
		SpeedEffect->DurationPolicy = EGameplayEffectDurationType::Infinite;
		FGameplayModifierInfo& Modifier = SpeedEffect->Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Speed;
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FScalableFloat(-200.0f);
		const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectToSelf(SpeedEffect, 1.0f, ASC->MakeEffectContext());
		TestEqual(TEXT("Sprint slowed once"), Movement->MaxWalkSpeed, 270.0f);
		TestEqual(TEXT("Crouch slowed once"), Movement->MaxWalkSpeedCrouched, 65.0f);
		Character->SetStrafeMovementMode(true);
		TestFalse(TEXT("Entering strafe cancels sprint"), Character->GetCharacterState().bIsSprinting);
		Character->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
		TestFalse(TEXT("Strafe rejects sprint"), Character->GetCharacterState().bIsSprinting);
		TestEqual(TEXT("Strafe slowed once"), Movement->MaxWalkSpeed, 110.0f);
		ASC->RemoveActiveGameplayEffect(Handle);
		TestEqual(TEXT("Strafe restored"), Movement->MaxWalkSpeed, 220.0f);
		TestEqual(TEXT("Crouch restored"), Movement->MaxWalkSpeedCrouched, 130.0f);
		Modifier.ModifierMagnitude = FScalableFloat(200.0f);
		const FActiveGameplayEffectHandle Boost = ASC->ApplyGameplayEffectToSelf(SpeedEffect, 1.0f, ASC->MakeEffectContext());
		TestEqual(TEXT("Boost respects strafe cap"), Movement->MaxWalkSpeed, 220.0f);
		TestEqual(TEXT("Boost respects crouch cap"), Movement->MaxWalkSpeedCrouched, 130.0f);
		Character->SetStrafeMovementMode(false);
		TestEqual(TEXT("Run follows boost"), Movement->MaxWalkSpeed, 600.0f);
		ASC->RemoveActiveGameplayEffect(Boost);
		Character->GetSharedCharacterState()->UpdateMovementInput(FVector2D::ZeroVector, 0);
		Character->ApplyGaitRequest(ECombatForgeGait::Sprint, true);
		TestEqual(TEXT("Idle restores run cap"), Movement->MaxWalkSpeed, 400.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeGroundMovementTest,
	"CombatForge.StateTree.GroundMovement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeGroundMovementTest::RunTest(const FString& Parameters)
{
	using namespace CombatForgeTags;
	UStateTree* Tree = LoadObject<UStateTree>(nullptr, TEXT("/CombatForge/StateTree/ST_GroundLocomotion.ST_GroundLocomotion"));
	FTestWorldWrapper World;
	if (!TestNotNull(TEXT("Ground locomotion tree"), Tree)
		|| !World.CreateTestWorld(EWorldType::Game) || !World.BeginPlayInTestWorld())
	{
		return false;
	}

	ACombatForgePlayerCharacter* Player = World.GetTestWorld()->SpawnActorDeferred<ACombatForgePlayerCharacter>(
		ACombatForgePlayerCharacter::StaticClass(), FTransform::Identity);
	UCombatForgeActionInput* Input = NewObject<UCombatForgeActionInput>(Player);
	Player->AddInstanceComponent(Input);
	Input->RegisterComponent();
	auto AddAxis = [Input](FGameplayTag Tag)
	{
		FCombatForgeInputTagBinding& Axis = Input->InputDirectionBindings.AddDefaulted_GetRef();
		Axis.EventTag = Tag;
		Axis.InputAction = NewObject<UInputAction>();
		Axis.InputAction->ValueType = EInputActionValueType::Axis2D;
		return Axis.InputAction.Get();
	};
	Player->GaitSettings.bEnabled = true;
	Player->GaitSettings.SprintThreshold = 0.625f;
	auto AddButton = [Input](FGameplayTag Tag)
	{
		UInputAction* Button = NewObject<UInputAction>();
		Input->SetInputActionBinding(Button, Tag);
		return Button;
	};
	const UInputAction* Walk = AddButton(CombatForge_Input_Walk);
	const UInputAction* Sprint = AddButton(CombatForge_Input_Sprint);
	const UInputAction* Crouch = AddButton(CombatForge_Input_Crouch);
	const UInputAction* Move = AddAxis(CombatForge_Event_Move);
	const UInputAction* Look = AddAxis(CombatForge_Event_Look);
	auto* Component = CastChecked<UCombatForgeCharacterStateTree>(Player->GetStateTreeComponent());
	Component->SetStateTree(Tree);
	Player->FinishSpawning(FTransform::Identity);
	AAIController* Controller = World.GetTestWorld()->SpawnActor<AAIController>();
	Controller->Possess(Player);
	Controller->SetActorTickEnabled(false);
	UEnhancedInputComponent* Enhanced = NewObject<UEnhancedInputComponent>(Player);
	Player->SetupPlayerInputComponent(Enhanced);
	auto Send = [Enhanced](const UInputAction* Action, ETriggerEvent Trigger, FVector2D Axis)
	{
		struct FAxisSample : FInputActionInstance
		{
			FAxisSample(const UInputAction* Action, ETriggerEvent Trigger, FVector2D Axis) : FInputActionInstance(Action)
			{
				TriggerEvent = Trigger;
				Value = FInputActionValue(Axis);
			}
		};
		for (const auto& Binding : Enhanced->GetActionEventBindings())
		{
			if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == Trigger)
			{
				Binding->Execute(FAxisSample(Action, Trigger, Axis));
			}
		}
	};

	const UCombatForgeCharacterState& State = Player->GetCharacterState();
	auto Tick = [&World]() { World.TickTestWorld(1.0f / 60.0f); };
	Tick();
	TestTrue(TEXT("Starts idle"), Component->IsRunning() && !State.bIsMoving);
	const FVector2D Forward(0.0, 0.5);
	Send(Move, ETriggerEvent::Triggered, Forward);
	Send(Look, ETriggerEvent::Triggered, Forward);
	TestEqual(TEXT("Move bypasses the event queue"), Component->ConsumeQueuedEventsByTag(CombatForge_Event_Move), 0);
	TestEqual(TEXT("Look bypasses the event queue"), Component->ConsumeQueuedEventsByTag(CombatForge_Event_Look), 0);
	Tick();
	TestTrue(TEXT("Move activates from intent"), State.bHasMovementInput && State.bIsMoving);
	TestTrue(TEXT("Look remains available to the tree"), State.bHasLookInput && State.LookInput == Forward);
	Tick();
	TestTrue(TEXT("Held analog movement applies once"), Player->GetLastMovementInputVector().Equals(FVector(0.5, 0, 0)));
	Controller->SetControlRotation(FRotator(0, 90, 0));
	Tick();
	TestTrue(TEXT("Held direction follows camera yaw"), Player->GetLastMovementInputVector().Equals(FVector(0, 0.5, 0)));

	Send(Sprint, ETriggerEvent::Started, {});
	Tick();
	TestTrue(TEXT("Below sprint threshold stays analog"), State.RequestedGait == ECombatForgeGait::Sprint
		&& !State.bIsSprinting && Player->GetLastMovementInputVector().Equals(FVector(0, 0.5, 0)));
	Send(Move, ETriggerEvent::Triggered, FVector2D(0, 0.625));
	Tick();
	TestTrue(TEXT("Threshold approves sprint without changing sample"), State.bIsSprinting
		&& State.MovementInput.Equals(FVector2D(0, 0.625)) && Player->GetLastMovementInputVector().Equals(FVector(0, 1, 0)));
	Send(Move, ETriggerEvent::Triggered, FVector2D(0.75, 0));
	Tick();
	TestTrue(TEXT("Sideways rejects sprint immediately"), !State.bIsSprinting
		&& Player->GetLastMovementInputVector().Equals(FVector(-0.75, 0, 0)));
	Send(Move, ETriggerEvent::Triggered, FVector2D(0, 0.75));
	Send(Walk, ETriggerEvent::Started, {});
	Tick();
	TestEqual(TEXT("Walk wins simultaneous holds"), State.ApprovedGait, ECombatForgeGait::Walk);
	Send(Walk, ETriggerEvent::Completed, {});
	Tick();
	TestTrue(TEXT("Walk release restores held sprint"), State.bIsSprinting);

	Component->StopLogic(TEXT("Leave locomotion"));
	Tick();
	TestTrue(TEXT("No active movement task, no movement applied"), !State.bIsMoving && Player->GetLastMovementInputVector().IsNearlyZero());
	Component->StartLogic();
	TestTrue(TEXT("Held input selects Move on re-entry"), State.bIsMoving);
	Tick();
	TestTrue(TEXT("Held sprint resumes after interruption"), State.bIsSprinting);
	Send(Sprint, ETriggerEvent::Canceled, {});
	Tick();
	TestTrue(TEXT("Sprint release restores analog"), !State.bIsSprinting
		&& Player->GetLastMovementInputVector().Equals(FVector(0, 0.75, 0)));
	Send(Move, ETriggerEvent::Completed, Forward);
	Send(Look, ETriggerEvent::Canceled, Forward);
	Tick();
	TestTrue(TEXT("Release returns to Idle"), !State.bHasMovementInput && !State.bIsMoving && Player->GetLastMovementInputVector().IsNearlyZero());
	TestTrue(TEXT("Canceled look clears"), !State.bHasLookInput && State.LookInput.IsNearlyZero());
	Send(Move, ETriggerEvent::Triggered, Forward);
	Tick();
	Send(Move, ETriggerEvent::Canceled, Forward);
	Tick();
	TestTrue(TEXT("Canceled movement returns to Idle"), !State.bIsMoving && State.MovementInput.IsNearlyZero());
	Send(Move, ETriggerEvent::Triggered, Forward);
	Send(Look, ETriggerEvent::Triggered, Forward);
	Send(Sprint, ETriggerEvent::Started, {});
	Send(Crouch, ETriggerEvent::Started, {});
	Tick();
	TestTrue(TEXT("Held crouch sampled"), State.bWantsCrouch);
	Controller->UnPossess();
	Tick();
	TestTrue(TEXT("Controller loss clears held axes"), !State.bHasMovementInput && !State.bHasLookInput && !State.bIsMoving);
	TestTrue(TEXT("Controller loss clears holds"), !State.bWantsCrouch && State.RequestedGait == ECombatForgeGait::Run);
	TestTrue(TEXT("Axes never become pending commands"), Input->GetPendingEvents().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatForgeFallAbilityTest, "CombatForge.StateTree.FallAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeFallAbilityTest::RunTest(const FString& Parameters)
{
	using namespace CombatForgeTags;
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	auto* Player = Fixture.Player;
	auto* State = Player->GetSharedCharacterState();
	FCombatForgeAbilityEventHandler Handler;
	Handler.EventTag = CombatForge_Event_Roll;
	Handler.AbilityTag = CombatForge_Event_SpecialAttack;
	const FDelegateHandle Registration = State->EventHandlerQueue.RegisterEventHandler(FConstStructView::Make(Handler));
	const FStateTreeSharedEvent Event(Handler.EventTag, {}, NAME_None);
	State->InputBuffer.Enqueue(CombatForge_Event_Jump);
	bool bConsumed = false;
	TestFalse(TEXT("Ungranted ability is rejected"), State->EventHandlerQueue.ProcessEvent(Player, Event, bConsumed));
	TestFalse(TEXT("Rejected event is not consumed"), bConsumed);

	auto* ASC = Player->GetAbilitySystemComponent();
	const auto Handle = ASC->GiveAbility(FGameplayAbilitySpec(UCombatForgeTestSummonAbility::StaticClass()));
	auto* Ability = CastChecked<UCombatForgeTestSummonAbility>(ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
	Ability->Configure();
	if (!TestTrue(TEXT("Fall starts"), Fixture.Start([](UStateTreeState& Root) { Root.AddTask<FCombatForgeTaskFall>(); })))
	{
		return false;
	}
	Fixture.World.TickTestWorld(1.0f / 60.0f);
	TestTrue(TEXT("Player is airborne"), State->bIsInAir);
	TestFalse(TEXT("Fall does not retry the rejected request"), Ability->IsActive());
	TestFalse(TEXT("Fall preserves combo input"), State->InputBuffer.IsEmpty());
	TestTrue(TEXT("New event is consumed"), State->EventHandlerQueue.ProcessEvent(Player, Event, bConsumed) && bConsumed);
	TestTrue(TEXT("Activation is immediate"), Ability->IsActive());
	TestTrue(TEXT("Successful activation clears combo input"), State->InputBuffer.IsEmpty());
	State->EventHandlerQueue.UnregisterEventHandler(Registration);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeJumpTest,
	"CombatForge.StateTree.Jump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeJumpTest::RunTest(const FString& Parameters)
{
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	ACombatForgePlayerCharacter* Player = Fixture.Player;
	UCombatForgeCharacterState* State = Player->GetSharedCharacterState();
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	UStateTreeComponent* Tree = Fixture.Component;
	UBoxComponent* Floor = NewObject<UBoxComponent>(Fixture.World.GetTestWorld()->SpawnActor<AActor>());
	Floor->SetBoxExtent(FVector(200, 200, 10));
	Floor->SetWorldLocation(FVector(0, 0, -Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 12));
	Floor->SetCollisionProfileName(TEXT("BlockAll"));
	Floor->RegisterComponent();
	Movement->SetMovementMode(MOVE_Walking);
	if (!TestTrue(TEXT("Root motion jump starts"), Fixture.Start([](UStateTreeState& Root)
	{
		UStateTreeState& Jump = Root.AddChildState(TEXT("Jump"));
		UStateTreeState& Done = Root.AddChildState(TEXT("Done"));
		Jump.AddTask<FCombatForgeTaskJump>().GetNode().bIsRootMotion = true;
		Jump.AddTransition(EStateTreeTransitionTrigger::OnEvent, CombatForgeTags::CombatForge_Event_MontageEnded,
			EStateTreeTransitionType::GotoState, &Done);
		Done.AddTask<FCombatForgeTaskProcessEvent>();
	})))
	{
		return false;
	}
	TestTrue(TEXT("Jump enables vertical root motion"), State->bIsJumping && Movement->IsFlying());
	Tree->SendStateTreeEvent(CombatForgeTags::CombatForge_Event_MontageEnded);
	Fixture.World.TickTestWorld(1.0f / 60.0f);
	TestFalse(TEXT("Transition clears Jump"), State->bIsJumping);
	TestTrue(TEXT("Grounded exit restores walking"), Movement->IsWalking());
	Tree->StopLogic(TEXT("Reset"));

	Movement->SetMovementMode(MOVE_Walking);
	Tree->StartLogic();
	Player->SetActorLocation(FVector(0, 0, 300));
	Movement->Velocity.Z = -120;
	Tree->StopLogic(TEXT("Interrupted in air"));
	TestTrue(TEXT("Airborne interruption falls without losing vertical speed"), Movement->IsFalling() && Movement->Velocity.Z == -120);

	Movement->SetMovementMode(MOVE_Custom, 7);
	Tree->StartLogic();
	Tree->StopLogic(TEXT("Restore custom mode"));
	TestTrue(TEXT("Custom mode survives Jump"), Movement->MovementMode == MOVE_Custom && Movement->CustomMovementMode == 7);
	Tree->StartLogic();
	Movement->SetMovementMode(MOVE_Falling);
	Tree->StopLogic(TEXT("Another system took over"));
	TestTrue(TEXT("Jump leaves a newer mode intact"), Movement->IsFalling() && !State->bIsJumping);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatForgeAirSteeringTest,
	"CombatForge.StateTree.AirSteering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatForgeAirSteeringTest::RunTest(const FString& Parameters)
{
	FPlayerTreeFixture Fixture;
	if (!Fixture.Initialize())
	{
		return false;
	}
	ACombatForgePlayerCharacter* Player = Fixture.Player;
	AAIController* Controller = Fixture.World.GetTestWorld()->SpawnActor<AAIController>();
	Controller->Possess(Player);
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	Movement->SetMovementMode(MOVE_Walking);
	if (!TestTrue(TEXT("Regular jump starts"), Fixture.Start([](UStateTreeState& Root)
	{
		Root.AddTask<FCombatForgeTaskJump>();
	})))
	{
		return false;
	}
	UCombatForgeCharacterState* State = Player->GetSharedCharacterState();
	auto TickJump = [&Fixture, Player]()
	{
		Fixture.World.TickTestWorld(1.0f / 60.0f);
		return Player->GetLastMovementInputVector();
	};
	State->UpdateMovementInput(FVector2D(0, 0.5), 0);
	TestTrue(TEXT("Analog steering"), TickJump().Equals(FVector(0.5, 0, 0)));
	TestTrue(TEXT("Jump launches and steers forward"), Movement->IsFalling() && Movement->Velocity.Z > 0 && Movement->Velocity.X > 0);
	TestTrue(TEXT("Held direction needs no event"), TickJump().Equals(FVector(0.5, 0, 0)));
	State->UpdateMovementInput(FVector2D(-1, 0), 0);
	TestTrue(TEXT("Jump follows changes of direction"), TickJump().Equals(FVector(0, -1, 0)));
	TestTrue(TEXT("Air control turns velocity"), Movement->Velocity.Y < 0);
	State->UpdateMovementInput(FVector2D::ZeroVector, 0);
	TestTrue(TEXT("Release stops steering"), TickJump().IsNearlyZero() && Movement->GetCurrentAcceleration().IsNearlyZero());
	Fixture.Component->StopLogic(TEXT("Leave regular jump"));
	TestTrue(TEXT("Regular jump leaves physics in control"), Movement->IsFalling());
	return true;
}

#endif
