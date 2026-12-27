// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeGrabThrowAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MeleeTraceComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeGrabThrowAbility)

void UCombatForgeGrabThrowAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	HeldTarget = nullptr;

	if (GrabMontage == nullptr)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	BoundMeleeTraceComponent = Character->FindComponentByClass<UMeleeTraceComponent>();
	if (BoundMeleeTraceComponent != nullptr)
	{
		BoundMeleeTraceComponent->OnTraceHit.AddDynamic(this, &ThisClass::HandleMeleeTraceHit);
	}

	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, GrabMontage);
	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::HandleMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::HandleMontageInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageInterrupted);
	MontageTask->ReadyForActivation();

	// The grab section misses unless a catch redirects it into the hold.
	MontageSetNextSectionName(GrabSectionName, MissSectionName);
}

void UCombatForgeGrabThrowAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
	UnbindMeleeTrace();
	// Release on every exit path, so an interrupted grab never leaves the target stuck in the grabber's hand.
	Release(*Character);
	Super::OnAbilityEnding(Character, bWasCancelled);
}

void UCombatForgeGrabThrowAbility::HandleMeleeTraceHit(UMeleeTraceComponent* ThisComponent, AActor* HitActor,
	const FVector& HitLocation, const FVector& HitNormal, FName HitBoneName, FGameplayTag HitTag,
	FMeleeTraceInstanceHandle TraceHandle)
{
	ACombatForgeCharacter* Character = GetCharacter();
	ACombatForgeCharacter* Target = GetGrabTarget();
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (Character == nullptr || Target == nullptr || HitActor != Target || AbilitySystemComponent == nullptr
		|| AbilitySystemComponent->GetCurrentMontageSectionName() != GrabSectionName
		|| !CanCatch(*Character, *Target))
	{
		return;
	}

	// One catch per activation; later trace windows in the montage cannot affect it.
	UnbindMeleeTrace();
	Catch(*Character, *Target);
	MontageSetNextSectionName(GrabSectionName, HoldSectionName);
}

void UCombatForgeGrabThrowAbility::HandleGrabHitEvent(FGameplayEventData Payload)
{
	StrikeHeldTarget(HoldHitSpec);
}

void UCombatForgeGrabThrowAbility::HandleThrowEvent(FGameplayEventData Payload)
{
	ACombatForgeCharacter* Character = GetCharacter();
	ACombatForgeCharacter* Target = HeldTarget;
	if (Character == nullptr || Target == nullptr)
	{
		return;
	}

	// Strike before release so the throw hit is still covered by the grabbed state and causes no hit reaction.
	StrikeHeldTarget(ThrowHitSpec);
	Release(*Character);
	CombatForgeKnockback::Apply(*Target, ThrowHitSpec.KnockbackMode, ThrowHitSpec.KnockbackStrength,
		ThrowHitSpec.KnockUpStrength, (Character->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal(),
		Character);
}

void UCombatForgeGrabThrowAbility::HandleMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UCombatForgeGrabThrowAbility::HandleMontageInterrupted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

bool UCombatForgeGrabThrowAbility::CanCatch(const ACombatForgeCharacter& Character,
	ACombatForgeCharacter& Target) const
{
	const UCombatForgeCharacterState* TargetState = Target.GetSharedCharacterState();
	return ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(&Target, &Character)
		&& !TargetState->HasStateTag(CombatForgeTags::CombatForge_State_Invulnerable)
		&& !TargetState->HasStateTag(CombatForgeTags::CombatForge_State_Grabbed);
}

void UCombatForgeGrabThrowAbility::Catch(ACombatForgeCharacter& Character, ACombatForgeCharacter& Target)
{
	HeldTarget = &Target;
	Target.GetSharedCharacterState()->AddStateTag(CombatForgeTags::CombatForge_State_Grabbed);

	UCharacterMovementComponent* TargetMovement = Target.GetCharacterMovement();
	TargetMovement->StopMovementImmediately();
	TargetMovement->DisableMovement();

	Character.GetCapsuleComponent()->IgnoreActorWhenMoving(&Target, true);
	Target.GetCapsuleComponent()->IgnoreActorWhenMoving(&Character, true);
	Target.AttachToComponent(Character.GetMesh(), FAttachmentTransformRules::KeepWorldTransform, GrabSocketName);
	HeldTargetOffset = bKeepCaughtTransform
		? FTransform(Target.GetActorQuat(), Target.GetActorLocation()).GetRelativeTransform(GetHoldFrame(Character))
		: FTransform(HoldRotationOffset, HoldLocationOffset);

	// Re-place the target once the grabber's pose is final each frame, so it tracks the socket without lag.
	BoneTransformsFinalizedHandle = Character.GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(
		FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &ThisClass::UpdateHeldTargetTransform));
	UpdateHeldTargetTransform();
	Target.SendEvent(CombatForgeTags::CombatForge_Event_Grabbed, FConstStructView(), GetClass()->GetFName());

	UAbilityTask_WaitGameplayEvent* GrabHitEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, CombatForgeTags::CombatForge_Event_GrabHit);
	GrabHitEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleGrabHitEvent);
	GrabHitEventTask->ReadyForActivation();

	UAbilityTask_WaitGameplayEvent* ThrowEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, CombatForgeTags::CombatForge_Event_Throw, nullptr, true);
	ThrowEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleThrowEvent);
	ThrowEventTask->ReadyForActivation();
}

void UCombatForgeGrabThrowAbility::Release(ACombatForgeCharacter& Character)
{
	ACombatForgeCharacter* Target = HeldTarget;
	if (Target == nullptr)
	{
		return;
	}

	HeldTarget = nullptr;
	if (BoneTransformsFinalizedHandle.IsValid())
	{
		Character.GetMesh()->UnregisterOnBoneTransformsFinalizedDelegate(BoneTransformsFinalizedHandle);
		BoneTransformsFinalizedHandle.Reset();
	}
	Target->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	// Stand the target upright, facing the grabber, so its thrown reaction starts from a known pose.
	const FVector DirectionToGrabber = (Character.GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
	Target->SetActorRotation(DirectionToGrabber.IsNearlyZero()
		? FRotator(0.0f, Target->GetActorRotation().Yaw, 0.0f)
		: DirectionToGrabber.ToOrientationRotator());

	Target->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Character.GetCapsuleComponent()->IgnoreActorWhenMoving(Target, false);
	Target->GetCapsuleComponent()->IgnoreActorWhenMoving(&Character, false);
	Target->GetSharedCharacterState()->RemoveStateTag(CombatForgeTags::CombatForge_State_Grabbed);
	Target->SendEvent(CombatForgeTags::CombatForge_Event_Thrown, FConstStructView(), GetClass()->GetFName());
}

void UCombatForgeGrabThrowAbility::StrikeHeldTarget(const FCombatForgeHitSpec& HitSpec) const
{
	ACombatForgeCharacter* Character = GetCharacter();
	if (Character == nullptr || HeldTarget == nullptr)
	{
		return;
	}

	FHitResult Hit;
	Hit.ImpactPoint = HeldTarget->GetActorLocation();
	Hit.ImpactNormal = (Character->GetActorLocation() - HeldTarget->GetActorLocation()).GetSafeNormal();
	FCombatForgeHitSpec HitSpecWithVisuals = HitSpec;
	UCombatForgeLibrary::AddImpactVisuals(HitSpecWithVisuals, ImpactVisuals);
	UCombatForgeLibrary::ProcessHit(Character, HeldTarget, Hit, HitSpecWithVisuals);
}

FTransform UCombatForgeGrabThrowAbility::GetHoldFrame(const ACombatForgeCharacter& Character) const
{
	const USkeletalMeshComponent* Mesh = Character.GetMesh();
	return FTransform(bUseSocketRotation ? Mesh->GetSocketQuaternion(GrabSocketName) : Character.GetActorQuat(),
		Mesh->GetSocketLocation(GrabSocketName));
}

void UCombatForgeGrabThrowAbility::UpdateHeldTargetTransform() const
{
	ACombatForgeCharacter* Character = GetCharacter();
	if (Character == nullptr || HeldTarget == nullptr)
	{
		return;
	}

	// Root offset from the bound point in the root's own rotation, read from the target's current pose so its
	// animation stays pinned. The bound point's rotation is ignored; the hold rotation applies to the root.
	FTransform RootInBound = FTransform::Identity;
	if (!bKeepCaughtTransform && !TargetBoundName.IsNone())
	{
		const FVector BoundLocation = HeldTarget->GetMesh()->GetSocketLocation(TargetBoundName);
		RootInBound.SetTranslation(
			HeldTarget->GetActorQuat().UnrotateVector(HeldTarget->GetActorLocation() - BoundLocation));
	}

	// The target stays attached to the socket, so setting its world transform stores a matching relative transform
	// for any later child update this frame.
	const FTransform HoldTransform = RootInBound * HeldTargetOffset * GetHoldFrame(*Character);
	HeldTarget->SetActorLocationAndRotation(HoldTransform.GetLocation(), HoldTransform.GetRotation());
}

void UCombatForgeGrabThrowAbility::UnbindMeleeTrace()
{
	if (BoundMeleeTraceComponent != nullptr)
	{
		BoundMeleeTraceComponent->OnTraceHit.RemoveDynamic(this, &ThisClass::HandleMeleeTraceHit);
		BoundMeleeTraceComponent = nullptr;
	}
}
