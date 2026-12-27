// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeEnemyCharacter.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Components/SplineComponent.h"
#include "Framework/CombatForgeEnemyController.h"
#include "Framework/CombatForgeEnemyState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeEnemyCharacter)

ACombatForgeEnemyCharacter::ACombatForgeEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer
		.SetDefaultSubobjectClass<UCombatForgeEnemyState>(TEXT("SharedCharacterState")))
{
	TeamId = ECombatForgeTeamId::Enemy;
	AIControllerClass = ACombatForgeEnemyController::StaticClass();
	// Enemy strafe blend spaces use an angle (-180..180) horizontal axis and a normalized speed vertical axis.
	StrafeMode = ECombatForgeStrafeMode::AngleAndSpeed;
}

void ACombatForgeEnemyCharacter::SetAttackParryWindowActive(bool bActive, bool bPerfectParry)
{
	UCombatForgeEnemyState* EnemyState = GetEnemyState();
	if (bActive)
	{
		EnemyState->AddStateTag(CombatForgeTags::CombatForge_State_ParryWindow);
		if (bPerfectParry)
		{
			EnemyState->AddStateTag(CombatForgeTags::CombatForge_State_PerfectParryWindow);
		}
	}
	else
	{
		EnemyState->RemoveStateTag(CombatForgeTags::CombatForge_State_ParryWindow);
		if (bPerfectParry)
		{
			EnemyState->RemoveStateTag(CombatForgeTags::CombatForge_State_PerfectParryWindow);
		}
	}
}

void ACombatForgeEnemyCharacter::SetPatrolPathActor(AActor* InPatrolPathActor)
{
	PatrolPathActor = InPatrolPathActor;
}

USplineComponent* ACombatForgeEnemyCharacter::GetPatrolSplineComponent() const
{
	return PatrolPathActor != nullptr ? PatrolPathActor->FindComponentByClass<USplineComponent>() : nullptr;
}
