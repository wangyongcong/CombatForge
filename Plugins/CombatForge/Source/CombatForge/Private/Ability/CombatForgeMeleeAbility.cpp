// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeMeleeAbility.h"

#include "Ability/CombatForgeAttributeSet.h"
#include "Ability/CombatForgeLibrary.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeUtility.h"
#include "Components/CapsuleComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeSummonedEntityInterface.h"
#include "MeleeTraceComponent.h"
#include "DrawDebugHelpers.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeMeleeAbility)

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_MeleeAbility, "CombatForge.Source.MeleeAbility");

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarMotionWarpDraw(
	TEXT("CombatForge.MotionWarp.Draw"),
	0,
	TEXT("Draw where each melee warping window is pulling the character, and which way it asks it to face."),
	ECVF_Cheat);
#endif

namespace
{
	/** Closest a published point may sit to the character. Facing rotation is undefined once the point is reached. */
	constexpr float MinWarpPointDistance = 25.0f;

	/** Facing the window is steering toward, which depends on what the notify does with the published point. */
	float GetDesiredYaw(const URootMotionModifier_Warp& WarpModifier, float YawToPoint, float PublishedYaw)
	{
		const float BaseYaw = WarpModifier.RotationType == EMotionWarpRotationType::Default ? PublishedYaw : YawToPoint;
		return FRotator::NormalizeAxis(BaseYaw + WarpModifier.AdditionalRotationOffset.Yaw);
	}

	float GetAuthoredYaw(const UAnimSequenceBase* Animation, float StartTime, float EndTime)
	{
		return UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation, StartTime, EndTime)
			.GetRotation().Rotator().Yaw;
	}

	float GetActorCollisionRadius(const AActor& Actor)
	{
		if (const ACharacter* Character = Cast<ACharacter>(&Actor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleRadius();
			}
		}

		return Actor.GetSimpleCollisionRadius();
	}

	float GetActorFootZ(const AActor& Actor)
	{
		if (const ACharacter* Character = Cast<ACharacter>(&Actor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Character->GetActorLocation().Z - Capsule->GetScaledCapsuleHalfHeight();
			}
		}

		return Actor.GetActorLocation().Z - Actor.GetSimpleCollisionHalfHeight();
	}

#if !UE_BUILD_SHIPPING
	/** Draws where an open warping window is pulling the character, and which way it is asking it to face. */
	void DrawWarpWindow(const ACombatForgeCharacter& Character, const FCombatForgeWarpTargetDef& Def,
		const URootMotionModifier_Warp& WarpModifier, const FCombatForgeWarpWindowState& WindowState,
		const FMotionWarpingTarget& PublishedTarget)
	{
		const UWorld* World = Character.GetWorld();
		if (World == nullptr)
		{
			return;
		}

		constexpr float OneFrame = 0.0f;
		const FVector SelfLocation = Character.GetActorLocation();
		const float FootOffset = Character.GetCapsuleComponent() != nullptr
			? Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 5.0f : 0.0f;
		const FVector Origin = SelfLocation - FVector(0.0f, 0.0f, FootOffset);
		// A window that ignores Z has its point's height overwritten with the character's own, so that height means
		// nothing: draw it on the ground, level with the arrows. Only a window that warps Z is drawn at its real
		// height, where the height is the point.
		FVector Point = PublishedTarget.GetTargetTrasform().GetLocation();
		if (WarpModifier.bIgnoreZAxis)
		{
			Point.Z = Origin.Z;
		}

		// Orange says the angle cap is holding the facing back from what the target asked for.
		const FColor Color = WindowState.bAngleClamped ? FColor::Orange : FColor::Green;
		FVector LabelLocation = Point;

		// Where the warp is pulling the character, with a grey marker for where the animation's own remaining root
		// motion would carry it: grey short of green means the warp is carrying the character further, beyond it
		// means the warp is holding it back. Only a window that translates has somewhere to pull it: for a
		// rotation only window the point sits on the target and just carries a direction, so drawing it there would
		// read as "walk here".
		if (WarpModifier.bWarpTranslation)
		{
			DrawDebugSphere(World, Point, 12.0f, 12, Color, false, OneFrame, SDPG_Foreground, 1.5f);
			DrawDebugLine(World, Origin, Point, Color, false, OneFrame, SDPG_Foreground, 1.0f);

			// ConvertLocalRootMotionToWorld is not const, though it only reads the component here.
			if (USkeletalMeshComponent* Mesh = Character.GetMesh())
			{
				const FTransform RemainingRootMotion = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(
					WarpModifier.GetAnimation(), FMath::Max(WarpModifier.CurrentPosition, WarpModifier.StartTime),
					WarpModifier.EndTime);
				const FVector GhostOffset = Mesh->ConvertLocalRootMotionToWorld(RemainingRootMotion).GetTranslation();
				DrawDebugSphere(World, Origin + GhostOffset, 10.0f, 12, FColor(120, 120, 120), false, OneFrame,
					SDPG_Foreground, 1.0f);
			}
		}

		// Which way it is asking the character to face, which is not the direction of the point on a window that
		// faces away from it.
		if (WarpModifier.bWarpRotation)
		{
			const float YawToPoint = ((Point - SelfLocation) * FVector(1.0f, 1.0f, 0.0f)).ToOrientationRotator().Yaw;
			const float DesiredYaw = GetDesiredYaw(WarpModifier, YawToPoint, PublishedTarget.Rotation.Yaw);
			const FVector ArrowEnd = Origin + FRotator(0.0f, DesiredYaw, 0.0f).Vector() * 160.0f;
			DrawDebugDirectionalArrow(World, Origin, ArrowEnd, 30.0f, FColor::Cyan, false, OneFrame,
				SDPG_Foreground, 2.0f);

			// Where the character looks now.
			const float SelfYaw = Character.GetActorRotation().Yaw;
			DrawDebugDirectionalArrow(World, Origin, Origin + FRotator(0.0f, SelfYaw, 0.0f).Vector() * 160.0f,
				30.0f, FColor::White, false, OneFrame, SDPG_Foreground, 2.0f);

			if (!WarpModifier.bWarpTranslation)
			{
				LabelLocation = ArrowEnd;
			}
		}

		DrawDebugString(World, LabelLocation + FVector(0.0f, 0.0f, 28.0f), Def.WarpTargetName.ToString(), nullptr,
			Color, OneFrame, true);
	}
#endif

	FVector GetWarpAimLocation(const AActor& Target, FName BoneName)
	{
		if (!BoneName.IsNone())
		{
			if (const ACharacter* TargetCharacter = Cast<ACharacter>(&Target))
			{
				if (const USkeletalMeshComponent* Mesh = TargetCharacter->GetMesh();
					Mesh != nullptr && Mesh->DoesSocketExist(BoneName))
				{
					return Mesh->GetSocketLocation(BoneName);
				}
			}
		}

		return Target.GetActorLocation();
	}
}

UCombatForgeMeleeAbility::UCombatForgeMeleeAbility(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	{
		static FName FuncName = FName(TEXT("K2_OnHitTarget"));
		UFunction* ShouldRespondFunction = GetClass()->FindFunctionByName(FuncName);
		bHasBlueprintOnHitTarget = CombatForgeUtility::IsFunctionImplementedInBlueprint(ShouldRespondFunction);
	}
}

void UCombatForgeMeleeAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	HitStopTargetsThisActivation.Reset();
	HitStopTargetsByTrace.Reset();
	VisualShakeTargetsByTrace.Reset();
	HitTargetsThisActivation.Reset();

	UpdateAttackDirection(Character);
	BindMeleeTrace(Character);
	BindMotionWarping(Character);

	SpawnerGroup.ResetSpawnIndex();
	if (SpawnGameplayEventTag.IsValid() && !Spawners.IsEmpty())
	{
		SpawnerGroup.OnActorSpawned.BindUObject(this, &ThisClass::HandleSpawnedActor);
		SpawnEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this, SpawnGameplayEventTag, nullptr, false, true);
		SpawnEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleSpawnGameplayEvent);
		SpawnEventTask->ReadyForActivation();
	}
}

void UCombatForgeMeleeAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
	Character->ClearFacingRequest(CombatForge_Source_MeleeAbility);
	UnbindMeleeTrace();
	UnbindMotionWarping();
	HitStopTargetsThisActivation.Reset();
	HitStopTargetsByTrace.Reset();
	VisualShakeTargetsByTrace.Reset();
	HitTargetsThisActivation.Reset();

	if (SpawnEventTask != nullptr)
	{
		SpawnEventTask->EndTask();
		SpawnEventTask = nullptr;
	}
	SpawnerGroup.Stop(bWasCancelled);

	Super::OnAbilityEnding(Character, bWasCancelled);
}

void UCombatForgeMeleeAbility::HandleSpawnGameplayEvent(FGameplayEventData Payload)
{
	(void)Payload;

	if (ACombatForgeCharacter* Character = GetCharacter())
	{
		SpawnerGroup.Start(Spawners, this, Character, Character);
	}
}

void UCombatForgeMeleeAbility::HandleSpawnedActor(AActor* SpawnedActor, int32 SpawnIndex)
{
	if (SpawnedActor->GetClass()->ImplementsInterface(UCombatForgeSummonedEntityInterface::StaticClass()))
	{
		ICombatForgeSummonedEntityInterface::Execute_OnSummoned(SpawnedActor, GetCharacter(), nullptr, SpawnIndex);
	}
}

void UCombatForgeMeleeAbility::OnMeleeHitTarget(AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload)
{
	(void)HitActor;
	(void)HitPayload;
}

bool UCombatForgeMeleeAbility::ShouldProcessMeleeHit(AActor* HitActor) const
{
	return HitActor != nullptr;
}

void UCombatForgeMeleeAbility::ModifyHitSpec(FCombatForgeHitSpec& HitSpec) const
{
	(void)HitSpec;
}

bool UCombatForgeMeleeAbility::ShouldLimitHitStopToOncePerTarget(
	const FCombatForgeHitSpec& HitSpec) const
{
	(void)HitSpec;
	return bHitStopOncePerTargetPerActivation;
}

float UCombatForgeMeleeAbility::CalculateDamage_Implementation(UAbilitySystemComponent* SourceASC,
	UAbilitySystemComponent* TargetASC) const
{
	const float MeleeDamageReduction = TargetASC != nullptr ? TargetASC->GetNumericAttribute(
		UCombatForgeAttributeSet::GetMeleeDamageReductionAttribute()) : 0.0f;
	const float DamageMultiplier = 1.0f - FMath::Clamp(MeleeDamageReduction, 0.0f, 1.0f);
	const float SourceMultiplier = SourceASC != nullptr ? SourceASC->GetNumericAttribute(
		UCombatForgeAttributeSet::GetMeleeDamageMultiplierAttribute()) : 1.0f;
	return BaseDamage * SourceMultiplier * DamageMultiplier;
}

void UCombatForgeMeleeAbility::UpdateAttackDirection(ACombatForgeCharacter* Character) const
{
	if (!bChangeAttackDirection)
	{
		return;
	}

	const UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	FVector Direction = FVector::ZeroVector;
	if (CharacterState->LockedOnTarget != nullptr)
	{
		Direction = CharacterState->LockedOnTarget->GetActorLocation() - Character->GetActorLocation();
		Direction.Z = 0.0f;
	}
	else if (CharacterState->bHasMovementInput)
	{
		Direction = FVector(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f);
	}

	if (Direction.IsNearlyZero())
	{
		return;
	}

	const float TargetYaw = Direction.ToOrientationRotator().Yaw;
	const bool bRotateImmediately = AttackDirectionRotationMode == ECombatForgeTurnMode::Instant
		|| (AttackDirectionRotationMode == ECombatForgeTurnMode::TurnSpeed && AttackDirectionTurnSpeed <= 0.0f)
		|| (AttackDirectionRotationMode == ECombatForgeTurnMode::Decay && DecayRate <= 0.0f);
	if (bRotateImmediately)
	{
		Character->SetActorRotation(FRotator(0.0f, TargetYaw, 0.0f));
		return;
	}

	FCombatForgeFacingRequest Request;
	Request.SourceTag = CombatForge_Source_MeleeAbility;
	Request.TargetType = EFacingTargetType::ExplicitYaw;
	Request.TargetYaw = TargetYaw;
	Request.TurnMode = AttackDirectionRotationMode;
	Request.TurnSpeed = AttackDirectionTurnSpeed;
	Request.DecayRate = DecayRate;
	Request.Priority = 0;
	Character->RequestFacing(Request);
}

void UCombatForgeMeleeAbility::HandleMeleeTraceHit(UMeleeTraceComponent* ThisComponent, AActor* HitActor,
	const FVector& HitLocation, const FVector& HitNormal, FName HitBoneName, FGameplayTag HitTag,
	FMeleeTraceInstanceHandle TraceHandle)
{
	if (!ShouldProcessMeleeHit(HitActor))
	{
		return;
	}

	AActor* SourceActor = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
	if (SourceActor == nullptr || SourceASC == nullptr)
	{
		return;
	}

	const FActiveMeleeTraceInfo* ActiveTrace = ThisComponent != nullptr
		? ThisComponent->FindActiveMeleeTrace(TraceHandle)
		: nullptr;
	const float TraceDamageMultiplier = ActiveTrace != nullptr ? ActiveTrace->DamageMultiplier : 1.0f;
	const float TracePostureDamageMultiplier = ActiveTrace != nullptr
		? ActiveTrace->PostureDamageMultiplier
		: 1.0f;
	// Temporarily disabled until per-trace knockback scaling is needed.
	// const float TraceKnockbackMultiplier = ActiveTrace != nullptr ? ActiveTrace->KnockbackMultiplier : 1.0f;

	FHitResult HitResult;
	HitResult.ImpactPoint = HitLocation;
	HitResult.Location = HitLocation;
	HitResult.ImpactNormal = HitNormal;
	HitResult.Normal = HitNormal;
	HitResult.BoneName = HitBoneName;

	FCombatForgeHitSpec HitSpec;
	HitSpec.DamageEffectClass = DamageEffectClass;
	HitSpec.DamageSetByCallerTag = DamageSetByCallerTag;
	HitSpec.Damage = CalculateDamage(SourceASC, TargetASC) * TraceDamageMultiplier;
	HitSpec.TraceDamageMultiplier = TraceDamageMultiplier;
	HitSpec.HitTag = HitTag;
	HitSpec.PostureDamageEffectClass = PostureDamageEffectClass;
	HitSpec.PostureDamageSetByCallerTag = PostureDamageSetByCallerTag;
	HitSpec.PostureDamage = PostureDamage * TracePostureDamageMultiplier;

	HitSpec.ExtraEffectClasses = ExtraEffectClasses;
	HitSpec.KnockbackMode = KnockbackMode;
	HitSpec.KnockbackStrength = KnockbackStrength;
	HitSpec.KnockUpStrength = KnockUpStrength;
	HitSpec.ImpactCueTag = ImpactCueTag;
	HitSpec.bUseImpactTimeDilation = bUseImpactTimeDilation;
	HitSpec.ImpactTimeDilation = bUseImpactTimeDilationOverride
		&& ImpactTimeDilationOverrideHitTags.HasTag(HitTag)
		? ImpactTimeDilationOverride
		: ImpactTimeDilation;
	HitSpec.ImpactTimeDilationScope = ImpactTimeDilationScope;
	HitSpec.ImpactTimeDilationTrigger = ImpactTimeDilationTrigger;
	const TWeakObjectPtr<AActor> VisualShakeTarget(HitActor);
	const bool bMatchesVisualShakeHitTag = ImpactVisualShakeHitTags.IsEmpty()
		|| ImpactVisualShakeHitTags.HasTag(HitTag);
	const TSet<TWeakObjectPtr<AActor>>* ShakenTargetsForTrace =
		VisualShakeTargetsByTrace.Find(TraceHandle.TraceHash);
	const bool bSuppressRepeatedVisualShake = bImpactVisualShakeOncePerTargetPerTrace
		&& ShakenTargetsForTrace != nullptr && ShakenTargetsForTrace->Contains(VisualShakeTarget);
	const bool bAllowImpactVisuals = bMatchesVisualShakeHitTag && !bSuppressRepeatedVisualShake;
	if (bAllowImpactVisuals)
	{
		UCombatForgeLibrary::AddImpactVisuals(HitSpec, ImpactVisuals);
	}
	const TWeakObjectPtr<AActor> HitTarget(HitActor);
	HitSpec.bFirstHitPerTargetInActivation = !HitTargetsThisActivation.Contains(HitTarget);
	ModifyHitSpec(HitSpec);
	const TWeakObjectPtr<AActor> HitStopTarget(HitActor);
	const bool bLimitHitStopToOncePerTarget = ShouldLimitHitStopToOncePerTarget(HitSpec);
	const TSet<TWeakObjectPtr<AActor>>* StoppedTargetsForTrace =
		HitStopTargetsByTrace.Find(TraceHandle.TraceHash);
	const bool bSuppressRepeatedHitStopForActivation = bLimitHitStopToOncePerTarget
		&& HitStopTargetsThisActivation.Contains(HitStopTarget);
	const bool bSuppressRepeatedHitStopForTrace = bHitStopOncePerTargetPerTrace
		&& StoppedTargetsForTrace != nullptr && StoppedTargetsForTrace->Contains(HitStopTarget);
	const bool bSuppressRepeatedHitStop = bSuppressRepeatedHitStopForActivation
		|| bSuppressRepeatedHitStopForTrace;
	if (bSuppressRepeatedHitStop)
	{
		HitSpec.bUseImpactTimeDilation = false;
	}

	const FCombatForgeHitProcessResult ProcessResult =
		UCombatForgeLibrary::ProcessHit(SourceActor, HitActor, HitResult, HitSpec);
	if (ProcessResult.bProcessed)
	{
		HitTargetsThisActivation.Add(HitTarget);
	}
	if (bLimitHitStopToOncePerTarget && !bSuppressRepeatedHitStop
		&& UCombatForgeLibrary::ShouldApplyImpactTimeDilation(ProcessResult, HitSpec))
	{
		HitStopTargetsThisActivation.Add(HitStopTarget);
	}
	if (bHitStopOncePerTargetPerTrace && !bSuppressRepeatedHitStop
		&& UCombatForgeLibrary::ShouldApplyImpactTimeDilation(ProcessResult, HitSpec))
	{
		HitStopTargetsByTrace.FindOrAdd(TraceHandle.TraceHash).Add(HitStopTarget);
	}
	if (HitSpec.UsesImpactVisuals() && ProcessResult.bProcessed && !ProcessResult.bConsumedByHitHandler)
	{
		VisualShakeTargetsByTrace.FindOrAdd(TraceHandle.TraceHash).Add(VisualShakeTarget);
	}
	if (!ProcessResult.bProcessed || ProcessResult.bConsumedByHitHandler)
	{
		return;
	}

	const float CurrentHealth = TargetASC != nullptr
		? TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetHealthAttribute())
		: 0.0f;
	const float MaxHealth = TargetASC != nullptr
		? TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetMaxHealthAttribute())
		: 0.0f;
	const float CurrentPosture = TargetASC != nullptr
		? TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetPostureAttribute())
		: 0.0f;
	const float MaxPosture = TargetASC != nullptr
		? TargetASC->GetNumericAttribute(UCombatForgeAttributeSet::GetMaxPostureAttribute())
		: 0.0f;

	OnMeleeHitTarget(HitActor, ProcessResult.HitPayload);

	if (bHasBlueprintOnHitTarget)
	{
		K2_OnHitTarget(HitActor, ProcessResult.HitPayload);
	}
}

void UCombatForgeMeleeAbility::BindMeleeTrace(ACombatForgeCharacter* Character)
{
	BoundCharacter = Character;
	BoundMeleeTraceComponent = Character->FindComponentByClass<UMeleeTraceComponent>();
	if (BoundMeleeTraceComponent != nullptr)
	{
		BoundMeleeTraceComponent->OnTraceHit.AddDynamic(this, &ThisClass::HandleMeleeTraceHit);
	}
}

void UCombatForgeMeleeAbility::UnbindMeleeTrace()
{
	if (BoundMeleeTraceComponent != nullptr)
	{
		BoundMeleeTraceComponent->OnTraceHit.RemoveDynamic(this, &ThisClass::HandleMeleeTraceHit);
	}

	BoundMeleeTraceComponent = nullptr;
	BoundCharacter = nullptr;
}

void UCombatForgeMeleeAbility::BindMotionWarping(ACombatForgeCharacter* Character)
{
	LiveWarpTargetNames.Reset();
	WarpWindowStates.Reset();

	if (WarpTargetDefs.Num() == 0 || Character->GetMotionWarpingComponent() == nullptr)
	{
		return;
	}

	BoundMotionWarpingComponent = Character->GetMotionWarpingComponent();
	BoundMotionWarpingComponent->OnPreUpdate.AddDynamic(this, &ThisClass::HandleWarpPreUpdate);
}

void UCombatForgeMeleeAbility::UnbindMotionWarping()
{
	if (BoundMotionWarpingComponent != nullptr)
	{
		BoundMotionWarpingComponent->OnPreUpdate.RemoveDynamic(this, &ThisClass::HandleWarpPreUpdate);

		for (const FCombatForgeWarpTargetDef& Def : WarpTargetDefs)
		{
			if (!Def.WarpTargetName.IsNone())
			{
				BoundMotionWarpingComponent->RemoveWarpTarget(Def.WarpTargetName);
			}
		}
	}

	BoundMotionWarpingComponent = nullptr;
	LiveWarpTargetNames.Reset();
	WarpWindowStates.Reset();
}

void UCombatForgeMeleeAbility::HandleWarpPreUpdate(UMotionWarpingComponent* MotionWarpingComp)
{
	if (MotionWarpingComp == nullptr)
	{
		return;
	}

	// Modifiers for windows that became relevant this frame already exist here, and none of them has looked for its
	// warp target yet, so a point published now is in place before the window's first update.
	TSet<FName> OpenWarpTargetNames;
	for (const URootMotionModifier* Modifier : MotionWarpingComp->GetModifiers())
	{
		const URootMotionModifier_Warp* WarpModifier = Cast<URootMotionModifier_Warp>(Modifier);
		if (WarpModifier == nullptr || WarpModifier->WarpTargetName.IsNone())
		{
			continue;
		}

		// Disabled windows never warp again, and windows past their end are about to be removed.
		const ERootMotionModifierState State = Modifier->GetState();
		if (State != ERootMotionModifierState::Waiting && State != ERootMotionModifierState::Active)
		{
			continue;
		}

		const FCombatForgeWarpTargetDef* Def = FindWarpTargetDef(WarpModifier->WarpTargetName);
		if (Def == nullptr)
		{
			continue;
		}

		OpenWarpTargetNames.Add(WarpModifier->WarpTargetName);
		const bool bWindowJustOpened = !LiveWarpTargetNames.Contains(WarpModifier->WarpTargetName);
		if (bWindowJustOpened)
		{
			const ACombatForgeCharacter* Character = GetCharacter();
			if (Character == nullptr)
			{
				continue;
			}

			const FTransform WindowRootMotion = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(
				WarpModifier->GetAnimation(), WarpModifier->StartTime, WarpModifier->EndTime);

			FCombatForgeWarpWindowState& WindowState = WarpWindowStates.FindOrAdd(WarpModifier->WarpTargetName);
			WindowState.StartLocation = Character->GetActorLocation();
			WindowState.StartYaw = Character->GetActorRotation().Yaw;
			WindowState.RootMotionDistance = WindowRootMotion.GetTranslation().Size2D();
			WindowState.LatchedTarget = nullptr;
			WindowState.bSourceResolved = false;
			WindowState.bTargetLatched = false;
			WindowState.bTurnChecked = false;
			WindowState.bAngleClamped = false;
		}

		FCombatForgeWarpWindowState* WindowState = WarpWindowStates.Find(WarpModifier->WarpTargetName);
		if (WindowState == nullptr)
		{
			continue;
		}

		if (bWindowJustOpened || ShouldUpdateWarpTarget(*Def, *WarpModifier))
		{
			PublishWarpTarget(*MotionWarpingComp, *Def, *WarpModifier, *WindowState);
		}

#if !UE_BUILD_SHIPPING
		if (CVarMotionWarpDraw.GetValueOnGameThread() > 0)
		{
			const ACombatForgeCharacter* Character = GetCharacter();
			const FMotionWarpingTarget* PublishedTarget = MotionWarpingComp->FindWarpTarget(WarpModifier->WarpTargetName);
			if (Character != nullptr && PublishedTarget != nullptr)
			{
				DrawWarpWindow(*Character, *Def, *WarpModifier, *WindowState, *PublishedTarget);
			}
		}
#endif
	}

	for (const FName& ClosedName : LiveWarpTargetNames.Difference(OpenWarpTargetNames))
	{
		WarpWindowStates.Remove(ClosedName);
	}

	LiveWarpTargetNames = MoveTemp(OpenWarpTargetNames);
}

bool UCombatForgeMeleeAbility::ShouldUpdateWarpTarget(const FCombatForgeWarpTargetDef& Def,
	const URootMotionModifier_Warp& WarpModifier) const
{
	if (Def.UpdateMode == ECombatForgeWarpUpdateMode::OnWindowStart)
	{
		return false;
	}

	if (Def.TrackingEndFraction >= 1.0f)
	{
		return true;
	}

	const float WindowDuration = FMath::Max(WarpModifier.EndTime - WarpModifier.StartTime, KINDA_SMALL_NUMBER);
	const float Progress = (WarpModifier.CurrentPosition - WarpModifier.StartTime) / WindowDuration;
	return Progress <= Def.TrackingEndFraction;
}

void UCombatForgeMeleeAbility::PublishWarpTarget(UMotionWarpingComponent& MotionWarpingComp,
	const FCombatForgeWarpTargetDef& Def, const URootMotionModifier_Warp& WarpModifier,
	FCombatForgeWarpWindowState& WindowState)
{
	const ACombatForgeCharacter* Character = GetCharacter();
	if (Character == nullptr)
	{
		return;
	}

	// Target or movement input is decided once, on the frame the window opens, and holds for the whole window. A
	// window that re-aimed part way through would snap, because the warp has less time left to cover the change.
	const AActor* Target = nullptr;
	if (Def.TargetSource != ECombatForgeWarpTargetSource::MovementInput)
	{
		if (!WindowState.bSourceResolved)
		{
			WindowState.bSourceResolved = true;
			if (AActor* Candidate = Character->GetSharedCharacterState()->LockedOnTarget)
			{
				if (CanWarpToTarget(Def, WarpModifier, WindowState, *Character, *Candidate))
				{
					WindowState.LatchedTarget = Candidate;
					WindowState.bTargetLatched = true;
				}
			}
		}

		if (WindowState.bTargetLatched)
		{
			Target = WindowState.LatchedTarget.Get();
			if (Target == nullptr)
			{
				// The target died or despawned mid-window. Leave the last point where it is rather than snapping.
				return;
			}
		}
	}

	if (Target == nullptr && Def.TargetSource == ECombatForgeWarpTargetSource::LockedOnTarget)
	{
		return;
	}

	const FVector SelfLocation = Character->GetActorLocation();
	FVector WarpOrigin = WindowState.StartLocation;
	FVector WarpDirection;
	float TravelDistance;
	float WarpHeight = SelfLocation.Z;

	if (Target == nullptr)
	{
		const UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		WarpDirection = CharacterState->bHasMovementInput
			? FVector(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f).GetSafeNormal()
			: Character->GetActorForwardVector().GetSafeNormal2D();
		if (WarpDirection.IsNearlyZero())
		{
			return;
		}

		// Steering keeps the point ahead of the character rather than anchored, so the direction stays meaningful
		// as the character travels. Beyond the window's own root motion, otherwise a Facing warp reaches the point
		// mid-window and turns the character around to keep looking at it.
		WarpOrigin = SelfLocation;
		TravelDistance = FMath::Max(Def.NoTargetDistance, WindowState.RootMotionDistance);
	}
	else if (!WarpModifier.bWarpTranslation)
	{
		// A window that only rotates has no use for the point's distance, just its direction, so aim from where the
		// character is now. Anchoring the point at the window's start would let it drift off the line to the target
		// as the character travels, swinging the facing the window asks for.
		WarpOrigin = SelfLocation;

		const FVector ToTarget = (GetWarpAimLocation(*Target, Def.TargetBoneName) - SelfLocation) * FVector(1.0f, 1.0f, 0.0f);
		const float TargetDistance = ToTarget.Size();
		if (TargetDistance <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		WarpDirection = ToTarget / TargetDistance;
		TravelDistance = FMath::Max(TargetDistance, MinWarpPointDistance);
	}
	else
	{
		const FVector ToTarget = (GetWarpAimLocation(*Target, Def.TargetBoneName) - WarpOrigin) * FVector(1.0f, 1.0f, 0.0f);
		const float TargetDistance = ToTarget.Size();
		if (TargetDistance <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		WarpDirection = ToTarget / TargetDistance;

		const float StandoffDistance = Def.StandoffGap + GetActorCollisionRadius(*Character) + GetActorCollisionRadius(*Target);
		TravelDistance = TargetDistance - StandoffDistance;
		if (Def.MaxWarpDistance >= 0.0f)
		{
			// The cap limits what the warp adds, never what the animation itself carries, so a cap below the window's
			// own root motion still lets the authored displacement play out in full.
			const float TravelCap = FMath::Max(Def.MaxWarpDistance, WindowState.RootMotionDistance);
			TravelDistance = FMath::Min(TravelDistance, TravelCap);
		}

		if (Def.bWarpVertically)
		{
			// The character's own height is where it is right now, which mid-jump is the apex. Aiming at the target's
			// feet instead is what lets the descent survive the warp.
			WarpHeight = GetActorFootZ(*Target);
		}
	}

	if (Def.bPreventBackwardWarp)
	{
		// Distances are measured from where the window opened, but the character has travelled since then. Keeping the
		// point at or ahead of where it stands now is what stops a clamped or already-reached point from dragging it
		// back, which would also undo the root motion it has played so far.
		const float TravelSoFar = FVector::DotProduct((SelfLocation - WarpOrigin) * FVector(1.0f, 1.0f, 0.0f), WarpDirection);
		TravelDistance = FMath::Max(TravelDistance, TravelSoFar);
	}

	FVector WarpLocation = WarpOrigin + WarpDirection * TravelDistance;
	WarpLocation.Z = WarpHeight;

	if (WarpModifier.bWarpRotation)
	{
		// Facing reads the direction from the character to the point every frame, so a point the character has
		// reached leaves the rotation undefined. Keep the point ahead, along the direction to the target rather than
		// along the vector to the point itself: once the character arrives, that vector flips sign every frame and
		// Facing chases it, spinning the character a full turn each time.
		FVector AheadDirection = WarpDirection;
		if (Target != nullptr)
		{
			const FVector ToTargetNow = (GetWarpAimLocation(*Target, Def.TargetBoneName) - SelfLocation) * FVector(1.0f, 1.0f, 0.0f);
			if (!ToTargetNow.IsNearlyZero())
			{
				AheadDirection = ToTargetNow.GetSafeNormal();
			}
		}

		const FVector ToWarpLocation = (WarpLocation - SelfLocation) * FVector(1.0f, 1.0f, 0.0f);
		if (FVector::DotProduct(ToWarpLocation, AheadDirection) < MinWarpPointDistance)
		{
			WarpLocation = SelfLocation + AheadDirection * MinWarpPointDistance;
			WarpLocation.Z = WarpHeight;
		}
	}

	// Clamp the final facing, including the rotation offset authored on the warp window.
	float YawToPoint = ((WarpLocation - SelfLocation) * FVector(1.0f, 1.0f, 0.0f)).ToOrientationRotator().Yaw;
	float DesiredYaw = GetDesiredYaw(WarpModifier, YawToPoint, WarpDirection.ToOrientationRotator().Yaw);
	const float DesiredDeltaYaw = FMath::FindDeltaAngleDegrees(WindowState.StartYaw, DesiredYaw);
	WindowState.bAngleClamped = FMath::Abs(DesiredDeltaYaw) > Def.MaxWarpAngle;
	if (WindowState.bAngleClamped)
	{
		// Swing the point around the character by however much the facing overshoots the cap.
		const float CappedDeltaYaw = FMath::Sign(DesiredDeltaYaw) * Def.MaxWarpAngle;
		const float Correction = CappedDeltaYaw - DesiredDeltaYaw;
		WarpDirection = WarpDirection.RotateAngleAxis(Correction, FVector::UpVector);
		WarpLocation = SelfLocation + (WarpLocation - SelfLocation).RotateAngleAxis(Correction, FVector::UpVector);
		WarpLocation.Z = WarpHeight;

		YawToPoint = FRotator::NormalizeAxis(YawToPoint + Correction);
		DesiredYaw = FRotator::NormalizeAxis(DesiredYaw + Correction);
	}

	// The published rotation only matters to windows using RotationType Default.
	const FRotator PublishedRotation = WarpDirection.ToOrientationRotator();
	MotionWarpingComp.AddOrUpdateWarpTargetFromLocationAndRotation(Def.WarpTargetName, WarpLocation, PublishedRotation);

	if (!WindowState.bTurnChecked && WarpModifier.bWarpRotation)
	{
		WindowState.bTurnChecked = true;

		// The engine blends from the animation's own remaining rotation toward the requested one and takes the shorter
		// arc between them, so the requested turn is scaled up or down but keeps the animation's direction. The
		// direction is only undecided when the two are half a turn apart, where the shorter arc is a coin toss and
		// the target's side decides it.
		const float SelfYaw = Character->GetActorRotation().Yaw;
		const float RequestedTurn = FMath::FindDeltaAngleDegrees(SelfYaw, DesiredYaw);
		// On the frame a window opens its modifier has not been updated yet, so CurrentPosition is still zero and
		// would measure the animation's turn from its very beginning instead of from the window.
		const float AuthoredTurnLeft = GetAuthoredYaw(WarpModifier.GetAnimation(),
			FMath::Max(WarpModifier.CurrentPosition, WarpModifier.StartTime), WarpModifier.EndTime);
		const float Disagreement = FMath::Abs(FMath::FindDeltaAngleDegrees(AuthoredTurnLeft, RequestedTurn));
		if (Disagreement > 170.0f)
		{
			UE_LOG(LogCombatForge, Warning,
				TEXT("Warp[%s] in %s asks for %.1f degrees while the animation turns %.1f within the window, %.1f ")
				TEXT("apart. That close to half a turn the way it resolves depends on the target's side, so the same ")
				TEXT("attack turns one way against a target on the left and the other way on the right."),
				*Def.WarpTargetName.ToString(), *GetNameSafe(WarpModifier.GetAnimation()),
				RequestedTurn, AuthoredTurnLeft, Disagreement);
		}
	}
}

bool UCombatForgeMeleeAbility::CanWarpToTarget(const FCombatForgeWarpTargetDef& Def,
	const URootMotionModifier_Warp& WarpModifier, const FCombatForgeWarpWindowState& WindowState,
	const ACombatForgeCharacter& Character, const AActor& Target) const
{
	// Only the mixed mode has anywhere else to go, only a window that translates can fall short, and an uncapped
	// window always reaches. Facing is never gated on distance.
	if (Def.TargetSource != ECombatForgeWarpTargetSource::TargetOrMovementInput
		|| !WarpModifier.bWarpTranslation || Def.MaxWarpDistance < 0.0f)
	{
		return true;
	}

	const FVector ToTarget =
		(GetWarpAimLocation(Target, Def.TargetBoneName) - WindowState.StartLocation) * FVector(1.0f, 1.0f, 0.0f);
	const float StandoffDistance = Def.StandoffGap + GetActorCollisionRadius(Character) + GetActorCollisionRadius(Target);
	const float RequiredTravel = ToTarget.Size() - StandoffDistance;
	return RequiredTravel <= FMath::Max(Def.MaxWarpDistance, WindowState.RootMotionDistance);
}

const FCombatForgeWarpTargetDef* UCombatForgeMeleeAbility::FindWarpTargetDef(FName WarpTargetName) const
{
	return WarpTargetDefs.FindByPredicate([WarpTargetName](const FCombatForgeWarpTargetDef& Def)
	{
		return Def.WarpTargetName == WarpTargetName;
	});
}
