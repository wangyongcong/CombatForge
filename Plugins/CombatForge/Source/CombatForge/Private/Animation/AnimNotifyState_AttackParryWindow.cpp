// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_AttackParryWindow.h"

#include "Framework/CombatForgeEnemyCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_AttackParryWindow)

UAnimNotifyState_AttackParryWindow::UAnimNotifyState_AttackParryWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 128, 64);
#endif
}

void UAnimNotifyState_AttackParryWindow::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeEnemyCharacter* EnemyCharacter = Cast<ACombatForgeEnemyCharacter>(MeshComp->GetOwner()))
		{
			EnemyCharacter->SetAttackParryWindowActive(true, bIsPerfectParryWindow);
		}
	}
}

void UAnimNotifyState_AttackParryWindow::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeEnemyCharacter* EnemyCharacter = Cast<ACombatForgeEnemyCharacter>(MeshComp->GetOwner()))
		{
			EnemyCharacter->SetAttackParryWindowActive(false, bIsPerfectParryWindow);
		}
	}
}
