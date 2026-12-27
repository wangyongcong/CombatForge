// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_AttackInputWindow.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

UAnimNotifyState_AttackInputWindow::UAnimNotifyState_AttackInputWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(0, 255, 255);
#endif
}

void UAnimNotifyState_AttackInputWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
	{
		Character->GetSharedCharacterState()->AddStateTag(CombatForgeTags::CombatForge_State_InputWindow);
	}
}

void UAnimNotifyState_AttackInputWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
	{
		Character->GetSharedCharacterState()->RemoveStateTag(CombatForgeTags::CombatForge_State_InputWindow);
	}
}
