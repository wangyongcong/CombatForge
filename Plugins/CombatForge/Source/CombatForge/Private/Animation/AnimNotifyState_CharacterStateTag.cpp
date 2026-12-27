// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_CharacterStateTag.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_CharacterStateTag)

UAnimNotifyState_CharacterStateTag::UAnimNotifyState_CharacterStateTag()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 192, 0);
#endif
}

void UAnimNotifyState_CharacterStateTag::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			Character->GetSharedCharacterState()->AddStateTag(StateTag);
		}
	}
}

void UAnimNotifyState_CharacterStateTag::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			Character->GetSharedCharacterState()->RemoveStateTag(StateTag);
		}
	}
}
