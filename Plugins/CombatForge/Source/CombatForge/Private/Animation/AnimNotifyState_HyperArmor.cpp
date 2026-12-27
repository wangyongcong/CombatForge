// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_HyperArmor.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_HyperArmor)

UAnimNotifyState_HyperArmor::UAnimNotifyState_HyperArmor()
{
#if WITH_EDITORONLY_DATA
    NotifyColor = FColor(64, 160, 255);
#endif
}

void UAnimNotifyState_HyperArmor::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

    if (MeshComp != nullptr)
    {
        if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
        {
            UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
            if (CharacterState) {
                CharacterState->HyperArmor = BeginHyperArmory;
                if (BeginHyperArmory == EHyperArmor::HIGH)
                {
                    CharacterState->AddStateTag(CombatForgeTags::CombatForge_State_HyperArmor);
                }
            }
        }
    }
}

void UAnimNotifyState_HyperArmor::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    if (MeshComp != nullptr)
    {
        if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
        {
            UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
            if (CharacterState) {
                CharacterState->HyperArmor = EndHyperArmory;
                if (BeginHyperArmory == EHyperArmor::HIGH)
                {
                    CharacterState->RemoveStateTag(CombatForgeTags::CombatForge_State_HyperArmor);
                }
            }
        }
    }
}
