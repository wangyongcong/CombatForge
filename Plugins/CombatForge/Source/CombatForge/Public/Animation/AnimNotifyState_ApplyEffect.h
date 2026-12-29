// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_ApplyEffect.generated.h"

class UGameplayEffect;

/** Applies a gameplay effect to the owner for this animation interval and removes it when the interval ends. */
UCLASS(meta = (DisplayName = "Apply Effect"))
class COMBATFORGE_API UAnimNotifyState_ApplyEffect
    : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    UAnimNotifyState_ApplyEffect();

    /** Effect applied to the owner while the notify is active. */
    UPROPERTY(EditAnywhere, Category = "Setup")
    TSubclassOf<UGameplayEffect> EffectClass;

    virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
        float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
    virtual void BranchingPointNotifyBegin(FBranchingPointNotifyPayload& Payload) override;
    virtual void BranchingPointNotifyEnd(FBranchingPointNotifyPayload& Payload) override;
    virtual FString GetNotifyName_Implementation() const override;

private:
    struct FWindow
    {
        TWeakObjectPtr<USkeletalMeshComponent> Mesh;
        int32 InstanceID;
        FActiveGameplayEffectHandle Handle;
    };

    TArray<FWindow, TInlineAllocator<2>> Windows;
};
