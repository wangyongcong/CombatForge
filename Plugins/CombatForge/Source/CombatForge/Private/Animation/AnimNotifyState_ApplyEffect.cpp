// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_ApplyEffect.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_ApplyEffect)

namespace
{
    UAbilitySystemComponent* GetOwnerAbilitySystem(const USkeletalMeshComponent* MeshComp)
    {
        return MeshComp != nullptr
            ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(MeshComp->GetOwner())
            : nullptr;
    }
}

UAnimNotifyState_ApplyEffect::UAnimNotifyState_ApplyEffect()
{
#if WITH_EDITORONLY_DATA
    NotifyColor = FColor(64, 200, 120);
#endif
}

void UAnimNotifyState_ApplyEffect::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

    if (EffectClass == nullptr)
    {
        return;
    }

    if (UAbilitySystemComponent* AbilitySystem = GetOwnerAbilitySystem(MeshComp))
    {
        AbilitySystem->BP_ApplyGameplayEffectToSelf(EffectClass, 1.0f, AbilitySystem->MakeEffectContext());
    }
}

void UAnimNotifyState_ApplyEffect::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    if (EffectClass == nullptr)
    {
        return;
    }

    if (UAbilitySystemComponent* AbilitySystem = GetOwnerAbilitySystem(MeshComp))
    {
        AbilitySystem->RemoveActiveGameplayEffectBySourceEffect(EffectClass, AbilitySystem, 1);
    }
}

FString UAnimNotifyState_ApplyEffect::GetNotifyName_Implementation() const
{
    return EffectClass != nullptr ? EffectClass->GetName() : Super::GetNotifyName_Implementation();
}
