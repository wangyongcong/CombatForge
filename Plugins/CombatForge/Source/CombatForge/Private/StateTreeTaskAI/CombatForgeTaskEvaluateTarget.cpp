// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskEvaluateTarget.h"

#include "Common/CombatForgeUtility.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeEnemyState.h"
#include "GameFramework/Actor.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskEvaluateTarget)

FCombatForgeTaskEvaluateTarget::FCombatForgeTaskEvaluateTarget()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif

}

EStateTreeRunStatus FCombatForgeTaskEvaluateTarget::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.MovementSamples.Reset();
	InstanceData.MovementEvaluationTime = 0.0f;
	InstanceData.MovementTrend = ETargetMovementTrend::Holding;
	InstanceData.MovementSampleTarget.Reset();
	return UpdateTargetInfo(Context, 0.0f);
}

EStateTreeRunStatus FCombatForgeTaskEvaluateTarget::Tick(FStateTreeExecutionContext& Context,
	const float DeltaTime) const
{
	return UpdateTargetInfo(Context, DeltaTime);
}

EStateTreeRunStatus FCombatForgeTaskEvaluateTarget::UpdateTargetInfo(FStateTreeExecutionContext& Context,
	const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	AActor* Target = CharacterState->LockedOnTarget.Get();
	if (Target == nullptr)
	{
		InstanceData.Distance = 0.0f;
		InstanceData.DistanceBand = EDistanceBand::OutOfRange;
		InstanceData.VerticalDistance = 0.0f;
		InstanceData.HeightBand = EHeightBand::Ground;
		InstanceData.Direction = FVector::ZeroVector;
		InstanceData.RelativeDirection = ECombatForgeDirection::Front;
		InstanceData.MovementSamples.Reset();
		InstanceData.MovementEvaluationTime = 0.0f;
		InstanceData.MovementTrend = ETargetMovementTrend::Holding;
		InstanceData.MovementSampleTarget.Reset();
		if (UCombatForgeEnemyState* EnemyState = InstanceData.EnemyState)
		{
			EnemyState->TargetDistance = InstanceData.Distance;
			EnemyState->TargetDistanceBand = InstanceData.DistanceBand;
			EnemyState->TargetVerticalDistance = InstanceData.VerticalDistance;
			EnemyState->TargetHeightBand = InstanceData.HeightBand;
			EnemyState->TargetDirection = InstanceData.Direction;
			EnemyState->TargetRelativeDirection = InstanceData.RelativeDirection;
			EnemyState->bHasLineOfSightToTarget = false;
			EnemyState->TargetMovementTrend = InstanceData.MovementTrend;
		}
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.MovementSampleTarget.Get() != Target)
	{
		InstanceData.MovementSamples.Reset();
		InstanceData.MovementEvaluationTime = 0.0f;
		InstanceData.MovementTrend = ETargetMovementTrend::Holding;
		InstanceData.MovementSampleTarget = Target;
	}

	const FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
	InstanceData.Distance = ToTarget.Size2D();
	InstanceData.VerticalDistance = FMath::Max(ToTarget.Z, 0.0f);
	InstanceData.Direction = ToTarget.GetSafeNormal2D();
	if (InstanceData.Distance <= InstanceData.PointBlankDistance)
	{
		InstanceData.DistanceBand = EDistanceBand::PointBlank;
	}
	else if (InstanceData.Distance <= InstanceData.CloseDistance)
	{
		InstanceData.DistanceBand = EDistanceBand::Close;
	}
	else if (InstanceData.Distance <= InstanceData.MidDistance)
	{
		InstanceData.DistanceBand = EDistanceBand::Mid;
	}
	else if (InstanceData.Distance <= InstanceData.FarDistance)
	{
		InstanceData.DistanceBand = EDistanceBand::Far;
	}
	else
	{
		InstanceData.DistanceBand = EDistanceBand::OutOfRange;
	}

	if (InstanceData.VerticalDistance <= InstanceData.GroundReachHeight)
	{
		InstanceData.HeightBand = EHeightBand::Ground;
	}
	else if (InstanceData.VerticalDistance <= InstanceData.MidAirReachHeight)
	{
		InstanceData.HeightBand = EHeightBand::MidAir;
	}
	else
	{
		InstanceData.HeightBand = EHeightBand::HighAir;
	}

	const FVector Forward = Character->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Character->GetActorRightVector().GetSafeNormal2D();
	const float ForwardDot = FVector::DotProduct(Forward, InstanceData.Direction);
	const float RightDot = FVector::DotProduct(Right, InstanceData.Direction);
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));
	InstanceData.RelativeDirection = CombatForgeUtility::ResolveSectorDirection(AngleDegrees);

	const FVector TargetForward = Target->GetActorForwardVector().GetSafeNormal2D();
	const float FacingEnemyDot = FVector::DotProduct(TargetForward, -InstanceData.Direction);

	InstanceData.MovementEvaluationTime += FMath::Max(DeltaTime, 0.0f);
	FCombatForgeTargetMovementSample& NewSample = InstanceData.MovementSamples.AddDefaulted_GetRef();
	NewSample.Time = InstanceData.MovementEvaluationTime;
	NewSample.Distance = InstanceData.Distance;
	NewSample.bFacingEnemy = FacingEnemyDot >= 0.0f;

	const float OldestAllowedTime = InstanceData.MovementEvaluationTime - InstanceData.MovementTrendDuration;
	while (InstanceData.MovementSamples.Num() > 2 && InstanceData.MovementSamples[1].Time <= OldestAllowedTime)
	{
		InstanceData.MovementSamples.RemoveAt(0, 1, EAllowShrinking::No);
	}

	InstanceData.MovementTrend = ETargetMovementTrend::Holding;
	const float SampleDuration = InstanceData.MovementSamples.Last().Time - InstanceData.MovementSamples[0].Time;
	if (InstanceData.MovementTrendDuration > 0.0f && SampleDuration >= InstanceData.MovementTrendDuration)
	{
		float OutwardDistance = 0.0f;
		float InwardDistance = 0.0f;
		float FacingEnemyDuration = 0.0f;
		for (int32 SampleIndex = 1; SampleIndex < InstanceData.MovementSamples.Num(); ++SampleIndex)
		{
			const FCombatForgeTargetMovementSample& PreviousSample = InstanceData.MovementSamples[SampleIndex - 1];
			const FCombatForgeTargetMovementSample& CurrentSample = InstanceData.MovementSamples[SampleIndex];
			const float DistanceDelta = CurrentSample.Distance - PreviousSample.Distance;
			OutwardDistance += FMath::Max(DistanceDelta, 0.0f);
			InwardDistance += FMath::Max(-DistanceDelta, 0.0f);
			FacingEnemyDuration += PreviousSample.bFacingEnemy ? CurrentSample.Time - PreviousSample.Time : 0.0f;
		}

		const float TotalMovementDistance = OutwardDistance + InwardDistance;
		const float NetDistanceChange = InstanceData.MovementSamples.Last().Distance
			- InstanceData.MovementSamples[0].Distance;
		const float FacingEnemyRatio = FacingEnemyDuration / SampleDuration;
		const float TrendConsistency = TotalMovementDistance > UE_SMALL_NUMBER
			? FMath::Max(OutwardDistance, InwardDistance) / TotalMovementDistance
			: 0.0f;

		if (NetDistanceChange >= InstanceData.MinimumTrendDistance
			&& TrendConsistency >= InstanceData.RequiredTrendConsistency)
		{
			if (FacingEnemyRatio >= InstanceData.RequiredFacingConsistency)
			{
				InstanceData.MovementTrend = ETargetMovementTrend::Retreating;
			}
			else if (1.0f - FacingEnemyRatio >= InstanceData.RequiredFacingConsistency)
			{
				InstanceData.MovementTrend = ETargetMovementTrend::Runaway;
			}
		}
		else if (NetDistanceChange <= -InstanceData.MinimumTrendDistance
			&& TrendConsistency >= InstanceData.RequiredTrendConsistency)
		{
			InstanceData.MovementTrend = ETargetMovementTrend::Approaching;
		}
	}

	if (UCombatForgeEnemyState* EnemyState = InstanceData.EnemyState)
	{
		EnemyState->TargetDistance = InstanceData.Distance;
		EnemyState->TargetDistanceBand = InstanceData.DistanceBand;
		EnemyState->TargetVerticalDistance = InstanceData.VerticalDistance;
		EnemyState->TargetHeightBand = InstanceData.HeightBand;
		EnemyState->TargetDirection = InstanceData.Direction;
		EnemyState->TargetRelativeDirection = InstanceData.RelativeDirection;
		EnemyState->bHasLineOfSightToTarget = true;
		EnemyState->TargetMovementTrend = InstanceData.MovementTrend;
	}

#if WITH_EDITORONLY_DATA
	CharacterState->PushDebugString(FString::Printf(TEXT("Distance: %.2f"), InstanceData.Distance));
	CharacterState->PushDebugString(FString::Printf(TEXT("DistanceBand: %s"),
		*StaticEnum<EDistanceBand>()->GetNameStringByValue(static_cast<int64>(InstanceData.DistanceBand))));
	CharacterState->PushDebugString(FString::Printf(TEXT("VerticalDistance: %.2f"), InstanceData.VerticalDistance));
	CharacterState->PushDebugString(FString::Printf(TEXT("HeightBand: %s"),
		*StaticEnum<EHeightBand>()->GetNameStringByValue(static_cast<int64>(InstanceData.HeightBand))));
	CharacterState->PushDebugString(FString::Printf(TEXT("RelativeDirection: %s"),
		*StaticEnum<ECombatForgeDirection>()->GetNameStringByValue(static_cast<int64>(InstanceData.RelativeDirection))));
	CharacterState->PushDebugString(FString::Printf(TEXT("TargetMovementTrend: %s"),
		*StaticEnum<ETargetMovementTrend>()->GetNameStringByValue(
			static_cast<int64>(InstanceData.MovementTrend))));
#endif

	return EStateTreeRunStatus::Running;
}
