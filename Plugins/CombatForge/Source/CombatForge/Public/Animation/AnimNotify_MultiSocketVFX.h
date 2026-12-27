// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "AnimNotify_MultiSocketVFX.generated.h"

/**
 *
 */

USTRUCT(BlueprintType)
struct FVFXSpawnTransform
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX Transform")
	FName SocketName = FName("root");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FRotator RotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX Transform")
	TEnumAsByte<EAttachLocation::Type> AttachRule = EAttachLocation::SnapToTargetIncludingScale;
};

UCLASS()
class COMBATFORGE_API UAnimNotify_MultiSocketVFX : public UAnimNotify
{
	GENERATED_BODY()

	public:
		virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	protected:

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
		TObjectPtr<UNiagaraSystem> VFXSystem;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
		FName SocketNames;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX Transform")
		TArray<FVFXSpawnTransform> SpawnTransforms;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX Attachment")
		bool bAttached = true;

};
