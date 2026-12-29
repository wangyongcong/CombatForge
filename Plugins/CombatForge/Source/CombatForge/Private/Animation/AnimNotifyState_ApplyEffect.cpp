// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_ApplyEffect.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Components/SkeletalMeshComponent.h"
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
        const FActiveGameplayEffectHandle Handle = AbilitySystem->BP_ApplyGameplayEffectToSelf(
            EffectClass, 1.0f, AbilitySystem->MakeEffectContext());
        if (Handle.IsValid())
        {
            Windows.RemoveAllSwap([](const FWindow& Window) { return !Window.Mesh.IsValid(); }, EAllowShrinking::No);
            Windows.Add({MeshComp, EventReference.GetNotifyInstanceID(), Handle});
        }
    }
}

void UAnimNotifyState_ApplyEffect::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);

    const int32 Index = Windows.IndexOfByPredicate([&](const FWindow& Window)
    {
        return Window.Mesh == MeshComp && Window.InstanceID == EventReference.GetNotifyInstanceID();
    });
    if (Index != INDEX_NONE)
    {
        const FActiveGameplayEffectHandle Handle = Windows[Index].Handle;
        Windows.RemoveAtSwap(Index, 1, EAllowShrinking::No);
        if (UAbilitySystemComponent* AbilitySystem = Handle.GetOwningAbilitySystemComponent())
        {
            AbilitySystem->RemoveActiveGameplayEffect(Handle, 1);
        }
    }
}

// Branching points bypass the queued notify instance ID assignment.
void UAnimNotifyState_ApplyEffect::BranchingPointNotifyBegin(FBranchingPointNotifyPayload& Payload)
{
    FAnimNotifyEventReference Reference;
    Reference.SetNotifyInstanceID(Payload.MontageInstanceID);
    NotifyBegin(Payload.SkelMeshComponent, Payload.SequenceAsset,
        Payload.NotifyEvent ? Payload.NotifyEvent->GetDuration() : 0.f, Reference);
}

void UAnimNotifyState_ApplyEffect::BranchingPointNotifyEnd(FBranchingPointNotifyPayload& Payload)
{
    FAnimNotifyEventReference Reference;
    Reference.SetNotifyInstanceID(Payload.MontageInstanceID);
    NotifyEnd(Payload.SkelMeshComponent, Payload.SequenceAsset, Reference);
}

FString UAnimNotifyState_ApplyEffect::GetNotifyName_Implementation() const
{
    return EffectClass != nullptr ? EffectClass->GetName() : Super::GetNotifyName_Implementation();
}
