// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotify_DeathFinished.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotify_DeathFinished)

UAnimNotify_DeathFinished::UAnimNotify_DeathFinished()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(32, 32, 32);
#endif
}

void UAnimNotify_DeathFinished::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (MeshComp == nullptr)
	{
		return;
	}

	ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner());
	if (Character == nullptr || Character->GetSharedCharacterState() == nullptr || !Character->GetSharedCharacterState()->bIsDeath)
	{
		return;
	}

	Character->SetActorHiddenInGame(true);
	TArray<AActor*> AttachedActors;
	Character->GetAttachedActors(AttachedActors, true, true);
	for (AActor* AttachedActor : AttachedActors)
	{
		if (AttachedActor != nullptr)
		{
			AttachedActor->SetActorHiddenInGame(true);
		}
	}
}
