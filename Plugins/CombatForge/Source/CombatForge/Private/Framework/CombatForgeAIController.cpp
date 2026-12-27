// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeAIController.h"

#include "Common/CombatForgeDeveloperSettings.h"
#include "Components/SceneComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "GenericTeamAgentInterface.h"
#include "Framework/CombatForgeAIMover.h"
#include "Framework/CombatForgeSplineMover.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "StateTree/CombatForgeCharacterAIStateTree.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeAIController)

ACombatForgeAIController::ACombatForgeAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	StateTree = CreateDefaultSubobject<UCombatForgeCharacterAIStateTree>(TEXT("StateTree"));
}

void ACombatForgeAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ActiveMover != nullptr)
	{
		ActiveMover->Tick(DeltaTime);
	}

	if (MovementGoalActor != nullptr && GetDefault<UCombatForgeDeveloperSettings>()->bShowAIMovementGoal)
	{
		UKismetSystemLibrary::DrawDebugSphere(
			this,
			MovementGoalActor->GetActorLocation(),
			10.0f,
			4,
			FLinearColor::Green,
			0.0f,
			1.0f,
			EDrawDebugSceneDepthPriorityGroup::Foreground);
	}
}

void ACombatForgeAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (const IGenericTeamAgentInterface* PawnTeamAgent = Cast<IGenericTeamAgentInterface>(InPawn))
	{
		SetGenericTeamId(PawnTeamAgent->GetGenericTeamId());
	}
	CreateMovementGoalActor();

	// A pawn spawned at runtime is possessed after this controller's BeginPlay, where the tree could not start
	// without a pawn. Start it on the next tick, once the pawn's own BeginPlay has granted its abilities.
	if (HasActorBegunPlay())
	{
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (GetPawn() != nullptr && !StateTree->IsRunning())
			{
				StateTree->StartLogic();
			}
		}));
	}
}

void ACombatForgeAIController::OnUnPossess()
{
	StopActiveMover(false);
	Super::OnUnPossess();
}

void ACombatForgeAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyMovementGoalActor();
	Super::EndPlay(EndPlayReason);
}

AActor* ACombatForgeAIController::GetMovementGoalActor() const
{
	return MovementGoalActor;
}

ECombatForgeTeamId ACombatForgeAIController::GetCombatTeamId() const
{
	return static_cast<ECombatForgeTeamId>(GetGenericTeamId().GetId());
}

bool ACombatForgeAIController::StartSplineMove(const FCombatForgeSplineMoveParams& Params)
{
	if (SplineMover == nullptr)
	{
		SplineMover = NewObject<UCombatForgeSplineMover>(this);
	}

	SplineMover->SetParams(Params);
	return SetActiveMover(SplineMover);
}

void ACombatForgeAIController::StopActiveMover(const bool bStopMovement)
{
	if (ActiveMover != nullptr)
	{
		ActiveMover->Stop();
		ActiveMover = nullptr;
	}

	if (bStopMovement)
	{
		StopMovement();
	}
}

void ACombatForgeAIController::CreateMovementGoalActor()
{
	if (MovementGoalActor != nullptr)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = GetPawn();
	SpawnParameters.Name = *FString::Printf(TEXT("CF_MoveGoal_%s"), *GetNameSafe(GetPawn()));
	MovementGoalActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParameters);
	if (MovementGoalActor == nullptr)
	{
		return;
	}

	USceneComponent* SceneRoot = NewObject<USceneComponent>(MovementGoalActor, TEXT("Root"));
	MovementGoalActor->AddInstanceComponent(SceneRoot);
	MovementGoalActor->SetRootComponent(SceneRoot);
	SceneRoot->RegisterComponent();

	MovementGoalActor->SetActorHiddenInGame(true);
	MovementGoalActor->SetActorEnableCollision(false);
	MovementGoalActor->SetReplicates(false);
}

void ACombatForgeAIController::DestroyMovementGoalActor()
{
	StopActiveMover(false);

	if (MovementGoalActor != nullptr)
	{
		MovementGoalActor->Destroy();
		MovementGoalActor = nullptr;
	}
}

bool ACombatForgeAIController::SetActiveMover(UCombatForgeAIMover* NewMover)
{
	StopActiveMover(false);
	if (NewMover == nullptr || !NewMover->Start(*this))
	{
		return false;
	}

	ActiveMover = NewMover;
	return true;
}
