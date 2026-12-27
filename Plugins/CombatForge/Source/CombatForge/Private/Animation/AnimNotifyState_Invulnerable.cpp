// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_Invulnerable.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_Invulnerable)

UAnimNotifyState_Invulnerable::UAnimNotifyState_Invulnerable()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(0, 255, 0);
#endif
}

void UAnimNotifyState_Invulnerable::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			if (Character->GetSharedCharacterState()->AddStateTag(
				CombatForgeTags::CombatForge_State_Invulnerable))
			{
				Character->SetInvulnerable(true);
			}
		}
	}
}

void UAnimNotifyState_Invulnerable::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp != nullptr)
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			if (Character->GetSharedCharacterState()->RemoveStateTag(
				CombatForgeTags::CombatForge_State_Invulnerable))
			{
				Character->SetInvulnerable(false);
			}
		}
	}
}
