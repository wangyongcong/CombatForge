// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_FacingWindow.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_AnimNotify, "CombatForge.Source.AnimNotify");

UAnimNotifyState_FacingWindow::UAnimNotifyState_FacingWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(128, 255, 0);
#endif
}

void UAnimNotifyState_FacingWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner());
	if (Character == nullptr)
	{
		return;
	}

	FCombatForgeFacingRequest Request;
	Request.SourceTag = SourceTag;
	Request.TargetType = TargetType;
	Request.TargetYaw = AngleOffset;
	Request.FacingSocketName = FacingSocketName;
	Request.TurnMode = TurnMode;
	Request.TurnSpeed = TurnSpeed;
	Request.DecayRate = DecayRate;
	Request.ToleranceDegrees = ToleranceDegrees;
	Request.Priority = Priority;
	Character->RequestFacing(Request);
}

void UAnimNotifyState_FacingWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	ACombatForgeCharacter* Character = Cast<ACombatForgeCharacter>(MeshComp->GetOwner());
	if (Character == nullptr)
	{
		return;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	Character->ClearFacingRequest(SourceTag);
}
