// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeTargetSensorComponent.h"

#include "CombatForge.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "Interface/CombatForgeTargetableInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTargetSensorComponent)

UCombatForgeTargetSensorComponent::UCombatForgeTargetSensorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bHiddenInGame = true;
	CanCharacterStepUpOn = ECB_No;
}

void UCombatForgeTargetSensorComponent::OnRegister()
{
	Super::OnRegister();
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UCombatForgeTargetSensorComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UCombatForgeTargetSensorComponent::HandleBeginOverlap);
	OnComponentEndOverlap.AddDynamic(this, &UCombatForgeTargetSensorComponent::HandleEndOverlap);
}

void UCombatForgeTargetSensorComponent::EnableSensor()
{
	if (bSensorEnabled)
	{
		return;
	}

	bSensorEnabled = true;
	ClearCandidates();
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	UpdateOverlaps();
	RefreshCandidates();
}

void UCombatForgeTargetSensorComponent::DisableSensor()
{
	if (!bSensorEnabled)
	{
		return;
	}

	bSensorEnabled = false;
	ClearCandidates();
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UCombatForgeTargetSensorComponent::ForEachValidCandidate(TFunctionRef<void(AActor&)> Callback)
{
	const AActor* SourceActor = GetOwner();
	for (auto It = Candidates.CreateIterator(); It; ++It)
	{
		AActor* Candidate = It->Get();
		if (Candidate == nullptr)
		{
			It.RemoveCurrent();
			continue;
		}
		if (ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(Candidate, SourceActor))
		{
			Callback(*Candidate);
		}
	}
}

void UCombatForgeTargetSensorComponent::GetValidCandidates(TArray<AActor*>& OutCandidates)
{
	OutCandidates.Reset();
	ForEachValidCandidate([&OutCandidates](AActor& Candidate)
	{
		OutCandidates.Add(&Candidate);
	});
}

bool UCombatForgeTargetSensorComponent::IsValidCandidate(const AActor* Candidate) const
{
	const AActor* SourceActor = GetOwner();
	return Candidate != nullptr
		&& Candidates.Contains(Candidate)
		&& ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(Candidate, SourceActor);
}

void UCombatForgeTargetSensorComponent::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// CF_LOG(TEXT("OVERLAP: %s.%s"), *OtherActor->GetActorNameOrLabel(), *OtherComp->GetPathName());
	AddCandidate(OtherActor);
}

void UCombatForgeTargetSensorComponent::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	// CF_LOG(TEXT("OVERLAP END: %s.%s"), *OtherActor->GetActorNameOrLabel(), *OtherComp->GetPathName());
	// UE removes this body from the sensor's overlap list before broadcasting EndOverlap.
	if (!IsOverlappingActor(OtherActor))
	{
		RemoveCandidate(OtherActor);
	}
}

void UCombatForgeTargetSensorComponent::HandleCandidateDestroyed(AActor* DestroyedActor)
{
	RemoveCandidate(DestroyedActor);
}

void UCombatForgeTargetSensorComponent::RefreshCandidates()
{
	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);
	for (AActor* OverlappingActor : OverlappingActors)
	{
		AddCandidate(OverlappingActor);
	}
}

void UCombatForgeTargetSensorComponent::AddCandidate(AActor* Candidate)
{
	if (!IsTargetableCandidate(Candidate, GetOwner()) || Candidates.Contains(Candidate))
	{
		return;
	}

	const int32 Index = Candidates.IndexOfByPredicate([Candidate](const TWeakObjectPtr<AActor>& Entry)
	{
		const AActor* Other = Entry.Get();
		if (!Other)
		{
			return false;
		}
		return Candidate->GetFName() == Other->GetFName()
			? Candidate->GetPathName() < Other->GetPathName()
			: Candidate->GetFName().LexicalLess(Other->GetFName());
	});
	Candidates.Insert(Candidate, Index == INDEX_NONE ? Candidates.Num() : Index);
	Candidate->OnDestroyed.AddDynamic(this, &UCombatForgeTargetSensorComponent::HandleCandidateDestroyed);
}

void UCombatForgeTargetSensorComponent::RemoveCandidate(AActor* Candidate)
{
	if (Candidate == nullptr)
	{
		return;
	}

	Candidate->OnDestroyed.RemoveDynamic(this, &UCombatForgeTargetSensorComponent::HandleCandidateDestroyed);
	Candidates.Remove(Candidate);
}

void UCombatForgeTargetSensorComponent::ClearCandidates()
{
	for (const TWeakObjectPtr<AActor>& Candidate : Candidates)
	{
		if (AActor* CandidateActor = Candidate.Get())
		{
			CandidateActor->OnDestroyed.RemoveDynamic(this, &UCombatForgeTargetSensorComponent::HandleCandidateDestroyed);
		}
	}

	Candidates.Reset();
}

bool UCombatForgeTargetSensorComponent::IsTargetableCandidate(const AActor* Candidate, const AActor* SourceActor) const
{
	if (Candidate == nullptr || Candidate == SourceActor)
	{
		return false;
	}

	return Candidate->GetClass()->ImplementsInterface(UCombatForgeTargetableInterface::StaticClass())
		&& ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(Candidate, SourceActor);
}
