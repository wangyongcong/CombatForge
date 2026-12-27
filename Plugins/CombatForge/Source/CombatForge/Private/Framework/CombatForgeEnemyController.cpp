// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeEnemyController.h"

#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeEnemyCharacter.h"
#include "Framework/CombatForgeEnemyState.h"
#include "Interface/CombatForgeTargetableInterface.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeEnemyController)

ACombatForgeEnemyController::ACombatForgeEnemyController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ACombatForgeEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	EnemyCharacter = Cast<ACombatForgeEnemyCharacter>(InPawn);
	if (EnemyCharacter == nullptr)
	{
		UE_LOG(LogCombatForge, Warning, TEXT("ACombatForgeEnemyController::OnPossess: Possessed pawn is not an ACombatForgeEnemyCharacter."));
		return;
	}

	UPathFollowingComponent* PathComponent = GetPathFollowingComponent();
	if (PathComponent != nullptr)
		PathComponent->PostProcessMove.BindUObject(this, &ACombatForgeEnemyController::OnPathFollowingPostProcessMove);
	BindPerceptionComponent();
	RefreshTargetFromPerception();
}

void ACombatForgeEnemyController::OnUnPossess()
{
	if (EnemyCharacter != nullptr)
	{
		UnbindPerceptionComponent();
		UPathFollowingComponent* PathComponent = GetPathFollowingComponent();
		if (PathComponent != nullptr)
			PathComponent->PostProcessMove.Unbind();
		SetCombatTarget(nullptr);
		EnemyCharacter = nullptr;
	}

	Super::OnUnPossess();
}

void ACombatForgeEnemyController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	ensure(EnemyCharacter != nullptr);
	// CF_LOG(TEXT("OnTargetPerceptionUpdated: %s"), *Actor->GetName());
	UpdateTargetFromPerception(Actor, Stimulus);
}

void ACombatForgeEnemyController::OnTargetPerceptionForgotten(AActor* Actor)
{
	ensure(EnemyCharacter != nullptr);
	// CF_LOG(TEXT("OnTargetPerceptionForgotten: %s"), *Actor->GetName());
	if (Actor == EnemyCharacter->GetEnemyState()->GetTarget())
	{
		RefreshTargetFromPerception();
	}
}

void ACombatForgeEnemyController::BindPerceptionComponent()
{
	if (UAIPerceptionComponent* EnemyPerceptionComponent = GetPerceptionComponent())
	{
		EnemyPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &ACombatForgeEnemyController::OnTargetPerceptionUpdated);
		EnemyPerceptionComponent->OnTargetPerceptionForgotten.AddDynamic(this, &ACombatForgeEnemyController::OnTargetPerceptionForgotten);
	}
}

void ACombatForgeEnemyController::UnbindPerceptionComponent()
{
	if (UAIPerceptionComponent* EnemyPerceptionComponent = GetPerceptionComponent())
	{
		EnemyPerceptionComponent->OnTargetPerceptionUpdated.RemoveDynamic(this, &ACombatForgeEnemyController::OnTargetPerceptionUpdated);
		EnemyPerceptionComponent->OnTargetPerceptionForgotten.RemoveDynamic(this, &ACombatForgeEnemyController::OnTargetPerceptionForgotten);
	}
}

void ACombatForgeEnemyController::SetCombatTarget(ACombatForgeCharacter* NewTarget)
{
	if (EnemyCharacter == nullptr)
	{
		return;
	}

	AActor* CurrentTarget = EnemyCharacter->GetEnemyState()->GetTarget();
	if (CurrentTarget == NewTarget && ObservedTarget.Get() == NewTarget)
	{
		return;
	}

	UnbindCombatTargetDeath();
	EnemyCharacter->GetEnemyState()->SetTarget(NewTarget);
	ObservedTarget = NewTarget;
	if (NewTarget != nullptr)
	{
		TargetDeathDelegateHandle = NewTarget->GetDeathDelegate().AddUObject(this, &ACombatForgeEnemyController::OnCombatTargetDeath);
	}
}

void ACombatForgeEnemyController::UnbindCombatTargetDeath()
{
	if (ObservedTarget.IsValid() && TargetDeathDelegateHandle.IsValid())
	{
		ObservedTarget->GetDeathDelegate().Remove(TargetDeathDelegateHandle);
	}
	ObservedTarget.Reset();
	TargetDeathDelegateHandle.Reset();
}

void ACombatForgeEnemyController::OnCombatTargetDeath(ACombatForgeCharacter* DeadTarget)
{
	if (EnemyCharacter == nullptr || DeadTarget != ObservedTarget.Get())
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = EnemyCharacter->GetAbilitySystemComponent())
	{
		AbilitySystemComponent->CancelAllAbilities();
	}
	StopActiveMover(true);
	SetCombatTarget(nullptr);
	RefreshTargetFromPerception();
	EnemyCharacter->SendEvent(CombatForgeTags::CombatForge_Event_TargetKilled);
}

void ACombatForgeEnemyController::RefreshTargetFromPerception()
{
	UAIPerceptionComponent* EnemyPerceptionComponent = GetPerceptionComponent();
	if (EnemyPerceptionComponent == nullptr) return;

	TArray<AActor*> PerceivedActors;
	EnemyPerceptionComponent->GetCurrentlyPerceivedActors(nullptr, PerceivedActors);

	ACombatForgeCharacter* BestTarget = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AActor* PerceivedActor : PerceivedActors)
	{
		ACombatForgeCharacter* Candidate = Cast<ACombatForgeCharacter>(PerceivedActor);
		if (Candidate == nullptr || !IsValidTarget(Candidate))
		{
			continue;
		}

		const float Score = CalculateTargetScore(*Candidate);
		if (Score < BestScore)
		{
			BestScore = Score;
			BestTarget = Candidate;
		}
	}

	SetCombatTarget(BestTarget);
	EnemyCharacter->SendEvent(CombatForgeTags::CombatForge_Event_TargetUpdated);
}

void ACombatForgeEnemyController::UpdateTargetFromPerception(AActor* Actor, const FAIStimulus& Stimulus)
{
	ACombatForgeCharacter* CurrentTarget = Cast<ACombatForgeCharacter>(EnemyCharacter->GetEnemyState()->GetTarget());
	ACombatForgeCharacter* Candidate = Cast<ACombatForgeCharacter>(Actor);
	if (Candidate == nullptr || !IsValidTarget(Candidate))
	{
		return;
	}

	if (!Stimulus.IsValid())
	{
		if (Candidate == CurrentTarget)
		{
			RefreshTargetFromPerception();
		}
		return;
	}

	if (CurrentTarget == nullptr || !IsValidTarget(CurrentTarget) || ShouldUpdateTarget(*Candidate, CurrentTarget))
	{
		SetCombatTarget(Candidate);
		EnemyCharacter->SendEvent(CombatForgeTags::CombatForge_Event_TargetUpdated);
	}
}

bool ACombatForgeEnemyController::IsValidTarget(const AActor* Candidate) const
{
	const ACombatForgeCharacter* CandidateCharacter = Cast<ACombatForgeCharacter>(Candidate);
	return CandidateCharacter != nullptr && CandidateCharacter != EnemyCharacter && CandidateCharacter->GetSharedCharacterState() != nullptr && !CandidateCharacter->GetSharedCharacterState()->bIsDeath && CandidateCharacter->GetClass()->ImplementsInterface(UCombatForgeTargetableInterface::StaticClass()) && ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(const_cast<ACombatForgeCharacter*>(CandidateCharacter), EnemyCharacter);
}

float ACombatForgeEnemyController::CalculateTargetScore(const ACombatForgeCharacter& Candidate) const
{
	return FVector::DistSquared(EnemyCharacter->GetActorLocation(), Candidate.GetActorLocation());
}

bool ACombatForgeEnemyController::ShouldUpdateTarget(const ACombatForgeCharacter& Candidate, const ACombatForgeCharacter* CurrentTarget) const
{
	return CurrentTarget == nullptr || CalculateTargetScore(Candidate) < CalculateTargetScore(*CurrentTarget);
}

void ACombatForgeEnemyController::OnPathFollowingPostProcessMove(UPathFollowingComponent*, FVector& MoveInput)
{
	MoveInput *= FMath::Max(EnemyCharacter->GetEnemyState()->MoveInputScale, 0.0f);
}
