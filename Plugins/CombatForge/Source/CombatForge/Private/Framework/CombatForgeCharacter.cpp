// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeCharacter.h"

#include "Ability/CombatForgeAbilitySet.h"
#include "Ability/CombatForgeAttributeSet.h"
#include "Ability/CombatForgeGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "EnhancedInputComponent.h"
#include "Input/CombatForgeInputComponent.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "Common/CombatForgeGameplayTags.h"
#include "GameFramework/SpringArmComponent.h"
#include "MotionWarpingComponent.h"
#include "TimeDilation/CombatForgeTimeDilationComponent.h"

ACombatForgeCharacter::ACombatForgeCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;

	// Let the camera drive facing indirectly while movement controls actual turn direction.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	MovementComponent->bOrientRotationToMovement = true;
	MovementComponent->bUseControllerDesiredRotation = false;
	MovementComponent->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	MovementComponent->MaxAcceleration = 1400.0f;
	MovementComponent->BrakingFrictionFactor = 1.0f;
	MovementComponent->bUseSeparateBrakingFriction = true;
	MovementComponent->GroundFriction = 8.0f;
	MovementComponent->MaxWalkSpeed = 420.0f;
	MovementComponent->MinAnalogWalkSpeed = 20.0f;
	MovementComponent->BrakingDecelerationWalking = 1400.0f;
	MovementComponent->BrakingDecelerationFalling = 800.0f;
	MovementComponent->AirControl = 0.2f;
	MovementComponent->JumpZVelocity = 450.0f;

	SharedCharacterState = CreateDefaultSubobject<UCombatForgeCharacterState>(TEXT("SharedCharacterState"));

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UCombatForgeAttributeSet>(TEXT("AttributeSet"));

	TimeDilationComponent = CreateDefaultSubobject<UCombatForgeTimeDilationComponent>(TEXT("TimeDilationComponent"));

	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
}

UAbilitySystemComponent* ACombatForgeCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACombatForgeCharacter::SetGenericTeamId(const FGenericTeamId& TeamID)
{
	TeamId = static_cast<ECombatForgeTeamId>(TeamID.GetId());

	if (IGenericTeamAgentInterface* ControllerTeamAgent = Cast<IGenericTeamAgentInterface>(Controller))
	{
		if (ControllerTeamAgent->GetGenericTeamId() != TeamID)
		{
			ControllerTeamAgent->SetGenericTeamId(TeamID);
		}
	}
}

FGenericTeamId ACombatForgeCharacter::GetGenericTeamId() const
{
	return FGenericTeamId(static_cast<uint8>(TeamId));
}

UStateTreeComponent* ACombatForgeCharacter::GetStateTreeComponent() const
{
	return FindComponentByClass<UStateTreeComponent>();
}

void ACombatForgeCharacter::SendGameplayEventToStateTree(const FGameplayTag EventTag) const
{
	if (EventTag.IsValid())
	{
		static const FName EventOrigin(TEXT("CombatForgeCharacter.SendGameplayEventToStateTree"));
		SendEvent(EventTag, FConstStructView(), EventOrigin);
	}
}

ECombatForgeHitHandleResult ACombatForgeCharacter::OnBeforeHit_Implementation(const FCombatForgeHitEventPayload& HitPayload)
{
	return ProcessHitHandlers(HitPayload);
}

void ACombatForgeCharacter::OnAfterHit_Implementation(const FCombatForgeHitEventPayload& HitPayload)
{
	if (SharedCharacterState->HasStateTag(CombatForgeTags::CombatForge_State_HyperArmor)
		&& !HitPayload.bBypassHyperArmor)
	{
		return;
	}

	// A held character's animation belongs to the grab that holds it, which releases it with its own event.
	if (SharedCharacterState->HasStateTag(CombatForgeTags::CombatForge_State_Grabbed))
	{
		return;
	}

	static const FName EventOrigin(TEXT("Character.OnHit"));
	if (HitPayload.HitData.HitTag.GetTagName().ToString() == TEXT("HitReaction.Knockdown"))
	{
		SetKnockdownSource(HitPayload.SourceActor);
		SendEvent(CombatForgeTags::CombatForge_Event_Knockdown, FConstStructView::Make(HitPayload), EventOrigin);
	}
	else
	{
		SendEvent(CombatForgeTags::CombatForge_Event_Hit, FConstStructView::Make(HitPayload), EventOrigin);
	}
}

bool ACombatForgeCharacter::CanBeTargetedBy_Implementation(const AActor* SourceActor) const
{
	return SharedCharacterState != nullptr && !SharedCharacterState->bIsDeath;
}

void ACombatForgeCharacter::NotifyDeath()
{
	DeathDelegate.Broadcast(this);
}

void ACombatForgeCharacter::SetInvulnerable_Implementation(bool)
{
}

bool ACombatForgeCharacter::RequestFacing(const FCombatForgeFacingRequest& Request)
{
	if (SharedCharacterState->FacingRequest.bActive
		&& Request.Priority < SharedCharacterState->FacingRequest.Priority)
	{
		return false;
	}

	if (!Request.SourceTag.IsValid())
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("Facing Request without source will be ignored."));
		return false;
	}

	SharedCharacterState->FacingRequest = Request;
	SharedCharacterState->FacingRequest.bActive = true;
	return true;
}

void ACombatForgeCharacter::ClearFacingRequest(FGameplayTag SourceTag)
{
	if (SharedCharacterState->FacingRequest.bActive && SharedCharacterState->FacingRequest.SourceTag == SourceTag)
	{
		SharedCharacterState->FacingRequest.bActive = false;
	}
}

void ACombatForgeCharacter::SetKnockdownSource(AActor* SourceActor)
{
	KnockdownSource = SourceActor;
}

bool ACombatForgeCharacter::FaceKnockdownSource()
{
	const AActor* SourceActor = KnockdownSource.Get();
	if (SourceActor == nullptr)
	{
		return false;
	}

	const FVector DirectionToSource = (SourceActor->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (DirectionToSource.IsNearlyZero())
	{
		return false;
	}

	const bool bHitFromBehind = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), DirectionToSource) < 0.0f;

	// A pending turn would rotate the character away again while the knockdown plays.
	SharedCharacterState->FacingRequest.bActive = false;
	SetActorRotation((bHitFromBehind ? -DirectionToSource : DirectionToSource).ToOrientationRotator());
	return bHitFromBehind;
}

void ACombatForgeCharacter::SetLockOnMovementMode(bool bLockOnEnabled, AActor* Target)
{
	const bool bEnableLockOn = bLockOnEnabled && Target != nullptr;
	SharedCharacterState->bIsLockedOn = bEnableLockOn;
	SharedCharacterState->LockedOnTarget = bEnableLockOn ? Target : nullptr;
	SetStrafeMovementMode(bEnableLockOn);
}

void ACombatForgeCharacter::SetStrafeMovementMode(bool bStrafeEnabled)
{
	// CF_LOG("STRAFE MODE %s", bStrafeEnabled ? TEXT("ON") : TEXT("OFF"));
	SharedCharacterState->bIsStrafing = bStrafeEnabled;

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->bOrientRotationToMovement = !bStrafeEnabled;
		MovementComponent->bUseControllerDesiredRotation = !bStrafeEnabled;
	}
	if (!bStrafeEnabled)
	{
		SharedCharacterState->StrafeSpeed = 0.0f;
		SharedCharacterState->StrafeDirection = 0.0f;
	}

	if (bStrafeEnabled && GaitSettings.bEnabled && SharedCharacterState->ApprovedGait == ECombatForgeGait::Sprint)
	{
		ApplyGaitRequest(ECombatForgeGait::Run, false);
	}
	else
	{
		ResolveMaxWalkSpeed();
	}
}

void ACombatForgeCharacter::SetCharacterStateCrouching(bool bInIsCrouching)
{
	if (bInIsCrouching)
	{
		if (bIsCrouched)
		{
			// A blocked stand may have cleared the request without expanding the capsule.
			GetCharacterMovement()->bWantsToCrouch = true;
		}
		else
		{
			Crouch();
		}
		ApplyGaitRequest(SharedCharacterState->ApprovedGait, false);
	}
	else
	{
		UnCrouch();
	}
}

void ACombatForgeCharacter::ApplyGaitRequest(ECombatForgeGait Request, bool bAllowSprint)
{
	if (!GaitSettings.bEnabled)
	{
		return;
	}

	UCombatForgeCharacterState& State = *SharedCharacterState;
	if (!State.bHasMovementInput)
	{
		Request = ECombatForgeGait::Run;
	}
	else if (Request == ECombatForgeGait::Sprint)
	{
		const double Forward = State.MovementInput.GetRotated(-GetControlRotation().Yaw).X;
		if (!bAllowSprint || State.bIsStrafing || bIsCrouched || GetCharacterMovement()->bWantsToCrouch
			|| Forward < GaitSettings.SprintThreshold)
		{
			Request = ECombatForgeGait::Run;
		}
	}
	if (State.ApprovedGait != Request)
	{
		State.ApprovedGait = Request;
		State.bIsSprinting = Request == ECombatForgeGait::Sprint;
		ResolveMaxWalkSpeed();
	}
}

void ACombatForgeCharacter::ResolveMaxWalkSpeed(float WalkSpeed)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const float BaseSpeed = AbilitySystemComponent->GetNumericAttributeBase(UCombatForgeAttributeSet::GetWalkSpeedAttribute());
	const float Scale = BaseSpeed > 0.0f ? WalkSpeed / BaseSpeed : 0.0f;
	const float SlowScale = BaseSpeed > 0.0f ? FMath::Min(Scale, 1.0f) : 1.0f;
	float Speed = WalkSpeed;
	if (GaitSettings.bEnabled)
	{
		if (SharedCharacterState->ApprovedGait == ECombatForgeGait::Walk)
		{
			Speed = GaitSettings.WalkSpeed * Scale;
		}
		else if (SharedCharacterState->ApprovedGait == ECombatForgeGait::Sprint)
		{
			Speed = GaitSettings.SprintSpeed * Scale;
		}
	}
	if (SharedCharacterState->bIsStrafing)
	{
		Speed = FMath::Min(Speed, MaxStrafeSpeed * SlowScale);
	}
	Movement->MaxWalkSpeed = Speed;
	if (GaitSettings.bEnabled)
	{
		Movement->MaxWalkSpeedCrouched = FMath::Min(Speed, GaitSettings.CrouchSpeed * SlowScale);
	}
}

void ACombatForgeCharacter::ResolveMaxWalkSpeed()
{
	const float WalkSpeed = AbilitySystemComponent->GetNumericAttribute(UCombatForgeAttributeSet::GetWalkSpeedAttribute());
	ResolveMaxWalkSpeed(WalkSpeed);
}

void ACombatForgeCharacter::AddAbilitySet(const UCombatForgeAbilitySet* AbilitySet)
{
	if (!HasAuthority())
	{
		return;
	}

	GrantAbilitySet(AbilitySet);
}

void ACombatForgeCharacter::RemoveAbilitySet(const UCombatForgeAbilitySet* AbilitySet)
{
	if (!HasAuthority())
	{
		return;
	}

	RemoveGrantedAbilitySet(AbilitySet);
}

void ACombatForgeCharacter::RegisterHitHandler(UCombatForgeGameplayAbility* Ability)
{
	if (Ability == nullptr)
	{
		return;
	}

	if (HitHandlers.ContainsByPredicate([Ability](const FCombatForgeHitHandler& Handler)
	{
		return Handler.Ability.Get() == Ability;
	}))
	{
		return;
	}

	FCombatForgeHitHandler& Handler = HitHandlers.AddDefaulted_GetRef();
	Handler.Ability = Ability;
}

void ACombatForgeCharacter::UnregisterHitHandler(UCombatForgeGameplayAbility* Ability)
{
	if (Ability == nullptr)
	{
		return;
	}

	const int32 HandlerIndex = HitHandlers.IndexOfByPredicate([Ability](const FCombatForgeHitHandler& Handler)
	{
		return Handler.Ability.Get() == Ability;
	});
	if (HandlerIndex == INDEX_NONE)
	{
		return;
	}

	if (HitHandlerProcessDepth > 0)
	{
		HitHandlers[HandlerIndex].Ability.Reset();
		bHasInvalidHitHandlers = true;
	}
	else
	{
		HitHandlers.RemoveAt(HandlerIndex);
	}
}

ECombatForgeHitHandleResult ACombatForgeCharacter::ProcessHitHandlers(const FCombatForgeHitEventPayload& HitPayload)
{
	if (HitPayload.SourceActor == nullptr)
	{
		return ECombatForgeHitHandleResult::Continue;
	}

	ECombatForgeHitHandleResult Result = ECombatForgeHitHandleResult::Continue;
	const int32 HandlerCount = HitHandlers.Num();
	++HitHandlerProcessDepth;

	for (int32 HandlerIndex = 0; HandlerIndex < HandlerCount; ++HandlerIndex)
	{
		TWeakObjectPtr<UCombatForgeGameplayAbility> Ability = HitHandlers[HandlerIndex].Ability;
		if (Ability.IsValid())
		{
			if (Ability->OnHit(HitPayload) == ECombatForgeHitHandleResult::Consume)
			{
				Result = ECombatForgeHitHandleResult::Consume;
				break;
			}
		}
		else
		{
			HitHandlers[HandlerIndex].Ability.Reset();
			bHasInvalidHitHandlers = true;
		}
	}

	--HitHandlerProcessDepth;
	if (HitHandlerProcessDepth == 0 && bHasInvalidHitHandlers)
	{
		HitHandlers.RemoveAll([](const FCombatForgeHitHandler& Handler)
		{
			return !Handler.Ability.IsValid();
		});
		bHasInvalidHitHandlers = false;
	}

	return Result;
}

void ACombatForgeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	CombatInput = FindComponentByClass<UCombatForgeInputComponent>();
	if (EnhancedInputComponent != nullptr && CombatInput != nullptr)
	{
		CombatInput->BindEnhancedInput(EnhancedInputComponent);
	}
}

void ACombatForgeCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	USkeletalMeshComponent* MeshComponent = GetMesh();
	MeshComponent->AddTickPrerequisiteActor(this);
	MeshComponent->AddTickPrerequisiteComponent(MovementComponent);
}

void ACombatForgeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCharacterState(DeltaSeconds);
}

void ACombatForgeCharacter::BeginPlay()
{
	Super::BeginPlay();

	ensure(SharedCharacterState != nullptr);
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	if (HasAuthority())
	{
		if (StartupAttributesEffectClass != nullptr)
		{
			const UGameplayEffect* StartupEffect = StartupAttributesEffectClass->GetDefaultObject<UGameplayEffect>();
			if (StartupEffect != nullptr)
			{
				AbilitySystemComponent->ApplyGameplayEffectToSelf(
					StartupEffect,
					1.0f,
					AbilitySystemComponent->MakeEffectContext());
			}
		}
		if (InitialAbilitySet != nullptr)
		{
			GrantAbilitySet(InitialAbilitySet);
		}
	}

	auto WalkSpeedAttribute = UCombatForgeAttributeSet::GetWalkSpeedAttribute();
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(WalkSpeedAttribute)
		.AddUObject(this, &ACombatForgeCharacter::OnWalkSpeedChanged);
	ResolveMaxWalkSpeed(AbilitySystemComponent->GetNumericAttribute(WalkSpeedAttribute));

	if (USpringArmComponent* CameraBoom = GetComponentByClass<USpringArmComponent>())
	{
		CameraBoom->AddTickPrerequisiteActor(this);
	}

	UpdateCharacterState(0);
}

void ACombatForgeCharacter::ApplyFacingRequest(float DeltaSeconds)
{
	FCombatForgeFacingRequest& Request = SharedCharacterState->FacingRequest;

	float TargetYaw;
	switch (Request.TargetType)
	{
	case EFacingTargetType::MovementInput:
		if (!SharedCharacterState->bHasMovementInput)
		{
			return;
		}
		TargetYaw = FVector(SharedCharacterState->MovementInput.X, SharedCharacterState->MovementInput.Y, 0.0f)
			.ToOrientationRotator().Yaw;
		break;
	case EFacingTargetType::LockedOnTarget:
	case EFacingTargetType::ExplicitActor:
		{
			const AActor* Target = Request.TargetType == EFacingTargetType::ExplicitActor
				? Request.TargetActor.Get() : SharedCharacterState->LockedOnTarget.Get();
			if (!IsValid(Target))
			{
				return;
			}

			const FVector ActorLocation = GetActorLocation();
			FVector FacingOrigin = ActorLocation;
			if (!Request.FacingSocketName.IsNone())
			{
				if (const USkeletalMeshComponent* MeshComponent = GetMesh();
					MeshComponent != nullptr && MeshComponent->DoesSocketExist(Request.FacingSocketName))
				{
					const FVector SocketLocation = MeshComponent->GetSocketTransform(
						Request.FacingSocketName, RTS_World).GetLocation();
					const FVector SocketOffset = SocketLocation - ActorLocation;
					const FVector ActorRight = GetActorRightVector().GetSafeNormal2D();
					const float LateralOffset = FVector::DotProduct(SocketOffset, ActorRight);
					FacingOrigin = ActorLocation + ActorRight * LateralOffset;
				}
			}

			const FVector ToTarget = Target->GetActorLocation() - FacingOrigin;
			const FVector FlatToTarget(ToTarget.X, ToTarget.Y, 0.0f);
			if (FlatToTarget.IsNearlyZero())
			{
				return;
			}
			TargetYaw = FMath::UnwindDegrees(FlatToTarget.ToOrientationRotator().Yaw + Request.TargetYaw);
			break;
		}
	case EFacingTargetType::ExplicitYaw:
		TargetYaw = Request.TargetYaw;
		break;

	default:
		Request.bActive = false;
		return;
	}

	const float CurrentYaw = GetActorRotation().Yaw;
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw);
	if (FMath::Abs(DeltaYaw) <= Request.ToleranceDegrees)
	{
		if (Request.TargetType == EFacingTargetType::ExplicitYaw)
			Request.bActive = false;
		return;
	}

	switch (Request.TurnMode)
	{
	case ECombatForgeTurnMode::Instant:
		SetActorRotation(FRotator(0.0f, TargetYaw, 0.0f));
		Request.bActive = false;
		break;

	case ECombatForgeTurnMode::Decay:
		{
			const float Alpha = 1.0f - FMath::Pow(2.0f, -Request.DecayRate * DeltaSeconds);
			const float NewYaw = CurrentYaw + DeltaYaw * FMath::Clamp(Alpha, 0.0f, 1.0f);
			SetActorRotation(FRotator(0.0f, NewYaw, 0.0f));
			break;
		}

	case ECombatForgeTurnMode::TurnSpeed:
	default:
		{
			const float NewYaw = FMath::FixedTurn(CurrentYaw, TargetYaw, Request.TurnSpeed * DeltaSeconds);
			SetActorRotation(FRotator(0.0f, NewYaw, 0.0f));
			break;
		}
	}
}

void ACombatForgeCharacter::ApplyLockOnRotation(float DeltaSeconds)
{
	const AActor* LockedOnTarget = SharedCharacterState->LockedOnTarget;
	if (LockedOnTarget == nullptr)
	{
		return;
	}

	const FVector FlatToTarget = (LockedOnTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (FlatToTarget.IsNearlyZero())
	{
		return;
	}

	const float CurrentYaw = GetActorRotation().Yaw;
	const float TargetYaw = FlatToTarget.ToOrientationRotator().Yaw;
	const float Rate = LockOnTurnSpeed;
	const float NewYaw = Rate < 0.f ? TargetYaw : FMath::FixedTurn(CurrentYaw, TargetYaw, Rate * DeltaSeconds);
	SetActorRotation(FRotator(0.0f, NewYaw, 0.0f));
}

void ACombatForgeCharacter::UpdateCharacterState(float DeltaSeconds)
{
	bool IsInAirPrev = SharedCharacterState->bIsInAir;
	bool IsFallingPrev = SharedCharacterState->Velocity.Z < 0.0f;
	bool IsMovingPrev = !FMath::IsNearlyZero(SharedCharacterState->HorizontalSpeed);

	SharedCharacterState->Velocity = GetVelocity();
	const FVector HorizontalVelocity(SharedCharacterState->Velocity.X, SharedCharacterState->Velocity.Y, 0.0f);
	SharedCharacterState->Speed = SharedCharacterState->Velocity.Size();
	const float HorizontalSpeed = HorizontalVelocity.Size2D();
	SharedCharacterState->HorizontalSpeed = HorizontalSpeed;

	const UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	const float NormalizedSpeedDivisor = MaxAnimWalkSpeed > 0.0f
		? MaxAnimWalkSpeed
		: MovementComponent->GetMaxSpeed();
	const float NormalizedSpeed = NormalizedSpeedDivisor > 0.0f
		? FMath::Clamp(HorizontalSpeed / NormalizedSpeedDivisor, 0.0f, 1.0f)
		: 0.0f;
	SharedCharacterState->NormalizedHorizontalSpeed = NormalizedSpeed;

	if (SharedCharacterState->bIsStrafing)
	{
		UpdateStrafeParams(HorizontalVelocity, HorizontalSpeed, NormalizedSpeed);
	}
	else
	{
		SharedCharacterState->StrafeState = EStrafeState::NONE;
	}

	SharedCharacterState->Acceleration = MovementComponent->GetCurrentAcceleration();
	SharedCharacterState->bIsInAir = MovementComponent->IsFalling() || MovementComponent->IsFlying();
	SharedCharacterState->bIsCrouching = bIsCrouched;
	SharedCharacterState->bIsFalling = MovementComponent->IsFalling();
	SharedCharacterState->HorizontalVelocity = HorizontalVelocity;
	SharedCharacterState->LastMovementInput = GetLastMovementInputVector();
	if (!bStateTreeDrivesMovementInput)
	{
		SharedCharacterState->MovementInput = FVector2D(SharedCharacterState->LastMovementInput);
		SharedCharacterState->bHasMovementInput = !SharedCharacterState->MovementInput.IsNearlyZero();
		SharedCharacterState->bIsMoving = HorizontalSpeed > KINDA_SMALL_NUMBER;
	}
	SharedCharacterState->FacingDirection = SharedCharacterState->bIsMoving
		? HorizontalVelocity.GetSafeNormal() : GetActorForwardVector();

	if (SharedCharacterState->HasStateTag(CombatForgeTags::CombatForge_State_Grabbed))
	{
		// The grabber's socket drives a held character's rotation.
	}
	else if (SharedCharacterState->FacingRequest.bActive)
	{
		ApplyFacingRequest(DeltaSeconds);
	}
	else if (SharedCharacterState->bIsLockedOn)
	{
		ApplyLockOnRotation(DeltaSeconds);
	}

	SharedCharacterState->FacingYaw = GetActorRotation().Yaw;
	SharedCharacterState->bIsGrounded = MovementComponent->IsMovingOnGround();

	// Detect state changes and send related events.

	bool IsMovingNow = !FMath::IsNearlyZero(SharedCharacterState->NormalizedHorizontalSpeed) || SharedCharacterState->bHasMovementInput;
	if (IsMovingPrev && !IsMovingNow)
	{
		SendEvent(CombatForgeTags::CombatForge_Event_StopGroundMove);
	}

	if (IsInAirPrev != SharedCharacterState->bIsInAir)
	{
		if (!SharedCharacterState->bIsInAir)
			SendEvent(CombatForgeTags::CombatForge_Event_Landed);
		else if (SharedCharacterState->Velocity.Z < 0.0f)
			SendEvent(CombatForgeTags::CombatForge_Event_Fall);
		else if (SharedCharacterState->Velocity.Z > 0.0f)
			SendEvent(CombatForgeTags::CombatForge_Event_Launched);
	}
	else if (SharedCharacterState->bIsInAir)
	{
		if (IsFallingPrev)
		{
			if (SharedCharacterState->Velocity.Z > 0.0f)
				SendEvent(CombatForgeTags::CombatForge_Event_Launched);
		}
		else if (SharedCharacterState->Velocity.Z < 0.0f)
			SendEvent(CombatForgeTags::CombatForge_Event_Fall);
	}

	// A deferred ability only survives the transition from jump to fall.
	if (SharedCharacterState->DeferredFallAbilityTag.IsValid()
		&& !SharedCharacterState->HasStateTag(CombatForgeTags::CombatForge_State_Jump)
		&& !SharedCharacterState->HasStateTag(CombatForgeTags::CombatForge_State_Fall))
	{
		SharedCharacterState->DeferredFallAbilityTag = FGameplayTag();
	}
}

void ACombatForgeCharacter::GrantAbilitySet(const UCombatForgeAbilitySet* AbilitySet)
{
	if (AbilitySet == nullptr)
	{
		return;
	}

	if (GrantedAbilitySets.ContainsByPredicate([AbilitySet](const FCombatForgeGrantedAbilitySet& GrantedSet)
	{
		return GrantedSet.AbilitySet == AbilitySet;
	}))
	{
		return;
	}

	FCombatForgeGrantedAbilitySet GrantedSet;
	GrantedSet.AbilitySet = AbilitySet;

	for (const FCombatForgeAbilitySetEntry& Entry : AbilitySet->Abilities)
	{
		if (Entry.AbilityClass == nullptr)
		{
			continue;
		}

		FGameplayAbilitySpec Spec(Entry.AbilityClass, Entry.AbilityLevel);
		GrantedSet.AbilityHandles.Add(AbilitySystemComponent->GiveAbility(Spec));
	}

	GrantedAbilitySets.Add(MoveTemp(GrantedSet));
}

void ACombatForgeCharacter::RemoveGrantedAbilitySet(const UCombatForgeAbilitySet* AbilitySet)
{
	if (AbilitySet == nullptr)
	{
		return;
	}

	const int32 GrantedSetIndex = GrantedAbilitySets.IndexOfByPredicate([AbilitySet](const FCombatForgeGrantedAbilitySet& GrantedSet)
	{
		return GrantedSet.AbilitySet == AbilitySet;
	});

	if (GrantedSetIndex == INDEX_NONE)
	{
		return;
	}

	const FCombatForgeGrantedAbilitySet& GrantedSet = GrantedAbilitySets[GrantedSetIndex];
	for (const FGameplayAbilitySpecHandle& AbilityHandle : GrantedSet.AbilityHandles)
	{
		if (AbilityHandle.IsValid())
		{
			AbilitySystemComponent->ClearAbility(AbilityHandle);
		}
	}

	GrantedAbilitySets.RemoveAt(GrantedSetIndex);
}

void ACombatForgeCharacter::OnWalkSpeedChanged(const FOnAttributeChangeData& Data)
{
	ResolveMaxWalkSpeed(Data.NewValue);
}

void ACombatForgeCharacter::UpdateStrafeParams(const FVector& HorizontalVelocity, float HorizontalSpeed, float NormalizedSpeed)
{
	SharedCharacterState->StrafeSpeed = 0.0f;
	SharedCharacterState->StrafeDirection = 0.0f;
	SharedCharacterState->StrafeDirectionType = EStrafeDirectionType::FORWARD;
	if (HorizontalSpeed > KINDA_SMALL_NUMBER)
	{
		const FVector MoveDirection = HorizontalVelocity / HorizontalSpeed;
		const float ForwardDot = FVector::DotProduct(MoveDirection, GetActorForwardVector().GetSafeNormal2D());
		const float RightDot = FVector::DotProduct(MoveDirection, GetActorRightVector().GetSafeNormal2D());
		const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));

		FVector2D Strafe;
		switch (StrafeMode)
		{
		case ECombatForgeStrafeMode::AngleAndSpeed:
			Strafe = CalculateAngleStrafe(AngleDegrees, HorizontalSpeed, NormalizedSpeed);
			break;
		case ECombatForgeStrafeMode::SquareDirection:
		default:
			Strafe = CalculateSquareStrafe(ForwardDot, RightDot);
			break;
		}
		SharedCharacterState->StrafeSpeed = Strafe.X;
		SharedCharacterState->StrafeDirection = Strafe.Y;
		SharedCharacterState->StrafeDirectionType = ClassifyStrafeDirection(AngleDegrees);

		if (SharedCharacterState->StrafeState == EStrafeState::NONE)
		{
			SharedCharacterState->StrafeState = EStrafeState::ENTER;
		}
	}
}

FVector2D ACombatForgeCharacter::CalculateSquareStrafe(float ForwardDot, float RightDot)
{
	// Scale so the larger component becomes 1, mapping the unit circle onto the unit square.
	// Diagonal movement then reaches the corner samples of the blend space.
	const float MaxComponent = FMath::Max(FMath::Abs(ForwardDot), FMath::Abs(RightDot));
	if (MaxComponent <= KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}

	const FVector2D Direction(ForwardDot, RightDot);
	return Direction * (Direction.Size() / MaxComponent);
}

FVector2D ACombatForgeCharacter::CalculateAngleStrafe(float AngleDegrees, float HorizontalSpeed, float NormalizedSpeed) const
{
	const float Speed = MaxAnimStrafeSpeed > 0.0f
		? FMath::Clamp(HorizontalSpeed / MaxAnimStrafeSpeed, 0.0f, 1.0f)
		: NormalizedSpeed;
	return FVector2D(Speed, AngleDegrees);
}

EStrafeDirectionType ACombatForgeCharacter::ClassifyStrafeDirection(float AngleDegrees)
{
	const float AbsAngle = FMath::Abs(AngleDegrees);
	const bool bLeft = AngleDegrees < 0.0f;
	if (AbsAngle < 22.5f)
	{
		return EStrafeDirectionType::FORWARD;
	}
	if (AbsAngle < 67.5f)
	{
		return bLeft ? EStrafeDirectionType::FORWARD_LEFT : EStrafeDirectionType::FORWARD_RIGHT;
	}
	if (AbsAngle < 112.5f)
	{
		return bLeft ? EStrafeDirectionType::LEFT : EStrafeDirectionType::RIGHT;
	}
	if (AbsAngle < 157.5f)
	{
		return bLeft ? EStrafeDirectionType::BACK_LEFT : EStrafeDirectionType::BACK_RIGHT;
	}
	return EStrafeDirectionType::BACK;
}
