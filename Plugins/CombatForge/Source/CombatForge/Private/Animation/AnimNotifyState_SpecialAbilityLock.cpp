// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_SpecialAbilityLock.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotifyState_SpecialAbilityLock)

UAnimNotifyState_SpecialAbilityLock::UAnimNotifyState_SpecialAbilityLock()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(196, 64, 255);
#endif
}

void UAnimNotifyState_SpecialAbilityLock::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	ACombatForgeCharacter* Character = MeshComp != nullptr
		? Cast<ACombatForgeCharacter>(MeshComp->GetOwner())
		: nullptr;
	if (Character == nullptr)
	{
		return;
	}

	if (UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState())
	{
		CharacterState->AddStateTag(StateTag);
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
	{
		AbilitySystemComponent->BlockAbilitiesWithTags(BlockedAbilityTags);
	}
}

void UAnimNotifyState_SpecialAbilityLock::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	ACombatForgeCharacter* Character = MeshComp != nullptr
		? Cast<ACombatForgeCharacter>(MeshComp->GetOwner())
		: nullptr;
	if (Character == nullptr)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
	{
		AbilitySystemComponent->UnBlockAbilitiesWithTags(BlockedAbilityTags);
	}

	if (UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState())
	{
		CharacterState->RemoveStateTag(StateTag);
	}
}
