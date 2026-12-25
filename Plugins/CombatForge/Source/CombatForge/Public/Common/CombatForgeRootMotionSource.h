// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Common/CombatForgeUtility.h"
#include "GameFramework/RootMotionSource.h"
#include "CombatForgeRootMotionSource.generated.h"

/** Root-motion movement shared by StateTree dash tasks. */
USTRUCT()
struct COMBATFORGE_API FRootMotionSource_MoveInterpolation : public FRootMotionSource
{
	GENERATED_USTRUCT_BODY()

	FRootMotionSource_MoveInterpolation();
	virtual ~FRootMotionSource_MoveInterpolation() override {}

	UPROPERTY()
	FVector StartLocation = FVector::ZeroVector;

	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;

	/** Not reflected; AddReferencedObjects keeps its Curve alive. */
	CombatForgeUtility::FMoveInterpolationParams InterpolationParams;

	virtual FRootMotionSource* Clone() const override;
	virtual bool Matches(const FRootMotionSource* Other) const override;
	virtual bool MatchesAndHasSameState(const FRootMotionSource* Other) const override;
	virtual bool UpdateStateFrom(
		const FRootMotionSource* SourceToTakeStateFrom,
		bool bMarkForSimulatedCatchup = false) override;
	virtual void PrepareRootMotion(
		float SimulationTime,
		float MovementTickTime,
		const ACharacter& Character,
		const UCharacterMovementComponent& MoveComponent) override;
	virtual UScriptStruct* GetScriptStruct() const override;
	virtual FString ToSimpleString() const override;
	virtual void AddReferencedObjects(class FReferenceCollector& Collector) override;
};

template<>
struct TStructOpsTypeTraits<FRootMotionSource_MoveInterpolation> :
	public TStructOpsTypeTraitsBase2<FRootMotionSource_MoveInterpolation>
{
	enum
	{
		WithCopy = true
	};
};
