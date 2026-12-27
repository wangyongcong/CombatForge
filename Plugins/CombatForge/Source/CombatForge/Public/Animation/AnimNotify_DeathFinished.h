// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_DeathFinished.generated.h"

/** Permanently hides the owning CombatForge character when its death montage reaches this notify. */
UCLASS(meta = (DisplayName = "Death Finished"))
class COMBATFORGE_API UAnimNotify_DeathFinished : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_DeathFinished();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
