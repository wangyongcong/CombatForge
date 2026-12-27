// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotify_StateTreeEvent.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"

void UAnimNotify_StateTreeEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!EventTag.IsValid() || MeshComp == nullptr)
	{
		return;
	}

	ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner());
	if (Character == nullptr)
	{
		return;
	}

	UE_LOG(LogCombatForge, Log, TEXT("[CF] AnimNotify Event %s"), *EventTag.ToString());
	const FConstStructView PayloadView = Payload.IsValid()
		? FConstStructView(Payload.GetScriptStruct(), Payload.GetMemory())
		: FConstStructView();
	Character->SendEvent(EventTag, PayloadView, GetClass()->GetFName());
}
