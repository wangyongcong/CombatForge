// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_ParryWindow.h"

#include "Framework/CombatForgePlayerCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_ParryWindow)

UAnimNotifyState_ParryWindow::UAnimNotifyState_ParryWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(64, 160, 255);
#endif
}

void UAnimNotifyState_ParryWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgePlayerCharacter* PlayerCharacter = Cast<ACombatForgePlayerCharacter>(MeshComp->GetOwner()))
		{
			PlayerCharacter->SetParryWindowActive(true);
		}
	}
}

void UAnimNotifyState_ParryWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgePlayerCharacter* PlayerCharacter = Cast<ACombatForgePlayerCharacter>(MeshComp->GetOwner()))
		{
			PlayerCharacter->SetParryWindowActive(false);
		}
	}
}
