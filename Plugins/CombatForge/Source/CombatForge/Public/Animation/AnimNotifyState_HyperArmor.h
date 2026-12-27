// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Framework/CombatForgeCharacterState.h"
#include "AnimNotifyState_HyperArmor.generated.h"

/** Enables the player's Hyper Armor and Blueprint-owned parry volume for this animation interval. */
UCLASS(meta = (DisplayName = "Hyper Armor"))
class COMBATFORGE_API UAnimNotifyState_HyperArmor
    : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    UAnimNotifyState_HyperArmor();

    UPROPERTY(EditAnywhere)
    EHyperArmor BeginHyperArmory = EHyperArmor::NONE;

    UPROPERTY(EditAnywhere)
    EHyperArmor EndHyperArmory = EHyperArmor::NONE;

    virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
        float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
};
