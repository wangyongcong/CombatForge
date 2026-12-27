// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_StateTreeEvent.h"

#include "Framework/CombatForgeCharacter.h"

static FConstStructView MakePayloadView(const FInstancedStruct& Payload)
{
	return Payload.IsValid()
		? FConstStructView(Payload.GetScriptStruct(), Payload.GetMemory())
		: FConstStructView();
}

void UAnimNotifyState_StateTreeEvent::NotifyBegin(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp && BeginEventTag.IsValid())
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			Character->SendEvent(BeginEventTag, MakePayloadView(Payload), GetClass()->GetFName());
		}
	}
}

void UAnimNotifyState_StateTreeEvent::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (bSendTickEvent && MeshComp && TickEventTag.IsValid())
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			Character->SendEvent(TickEventTag, MakePayloadView(Payload), GetClass()->GetFName());
		}
	}
}

void UAnimNotifyState_StateTreeEvent::NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp && EndEventTag.IsValid())
	{
		if (ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner()))
		{
			Character->SendEvent(EndEventTag, MakePayloadView(Payload), GetClass()->GetFName());
		}
	}
}
