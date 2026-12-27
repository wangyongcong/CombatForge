// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/AnimNotify_MultiSocketVFX.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_MultiSocketVFX::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp || !VFXSystem || SpawnTransforms.Num() == 0)
	{
		return;
	}

	for (const FVFXSpawnTransform& SpawnData : SpawnTransforms)
	{
		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			VFXSystem,
			MeshComp,
			SpawnData.SocketName,
			SpawnData.LocationOffset,
			SpawnData.RotationOffset,
			SpawnData.AttachRule,
			true,  // bAutoDestroy
			true,  // bAutoActivate
			ENCPoolMethod::AutoRelease,
			true   // bPreCullCheck
		);
	}
}
