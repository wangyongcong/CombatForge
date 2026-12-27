// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_AttackTransitionWindow.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

UAnimNotifyState_AttackTransitionWindow::UAnimNotifyState_AttackTransitionWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(0, 255, 0);
#endif
}

void UAnimNotifyState_AttackTransitionWindow::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
	{
		Character->GetSharedCharacterState()->AddStateTag(CombatForgeTags::CombatForge_State_TransitionWindow);
	}
}

void UAnimNotifyState_AttackTransitionWindow::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
	{
		Character->GetSharedCharacterState()->RemoveStateTag(CombatForgeTags::CombatForge_State_TransitionWindow);
	}
}
