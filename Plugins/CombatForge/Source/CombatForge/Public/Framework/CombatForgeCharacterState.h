// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StateTree/CombatForgeEventHandler.h"
#include "Containers/Queue.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameplayTagContainer.h"
#include "StructUtils/SharedStruct.h"
#include "StructUtils/StructView.h"
#include "UObject/Object.h"
#include "CombatForgeCharacterState.generated.h"

class AActor;
class ACombatForgeCharacter;

USTRUCT()
struct COMBATFORGE_API FCombatForgeEventHandlerQueue
{
	GENERATED_BODY()

	[[nodiscard]] FDelegateHandle RegisterEventHandler(FConstStructView Handler);
	void UnregisterEventHandler(FDelegateHandle Handle);
	void Reset();
	bool ProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event, bool& bConsumeEvent) const;

private:
	using FHandlerList = TArray<FDelegateHandle, TInlineAllocator<8>>;
	TMap<FGameplayTag, FHandlerList> HandlersByEvent;
	TMap<FDelegateHandle, FConstSharedStruct> Handlers;
};

UENUM(BlueprintType)
enum class ECombatForgeTurnMode : uint8
{
	Instant,
	TurnSpeed,
	Decay
};

UENUM(BlueprintType)
enum class EFacingTargetType : uint8
{
	LockedOnTarget,
	MovementInput,
	ExplicitYaw,
	ExplicitActor UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EStrafeDirectionType : uint8
{
	FORWARD = 0,
	BACK,
	RIGHT,
	LEFT,
	BACK_LEFT,
	BACK_RIGHT,
	FORWARD_LEFT,
	FORWARD_RIGHT
};

UENUM(BlueprintType)
enum class EStrafeState : uint8
{
	NONE = 0,
	ENTER,
	STRAFE,
	EXIT
};

/** Reaction resistance while an attack window is open. LOW is reserved and behaves as NONE today. */
UENUM(BlueprintType)
enum class EHyperArmor : uint8
{
	NONE = 0,
	LOW,
	HIGH,
};

/** How StrafeSpeed and StrafeDirection are computed while strafing. Must match the layout of the strafe blend space. */
UENUM(BlueprintType)
enum class ECombatForgeStrafeMode : uint8
{
	/** StrafeSpeed = forward component, StrafeDirection = right component, both -1..1, mapped onto the unit square. Speed is not encoded. */
	SquareDirection,
	/** StrafeSpeed = horizontal speed normalized by MaxAnimStrafeSpeed (0..1), StrafeDirection = movement angle relative to facing in degrees (-180..180, positive = right). */
	AngleAndSpeed,
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeFacingRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	FGameplayTag SourceTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	EFacingTargetType TargetType = EFacingTargetType::LockedOnTarget;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> TargetActor;

	/** Absolute yaw for ExplicitYaw, or a signed offset from the direction to the target actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	float TargetYaw = 0.0f;

	/** Optional socket used to offset the facing origin laterally toward the target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	FName FacingSocketName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	ECombatForgeTurnMode TurnMode = ECombatForgeTurnMode::TurnSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	float TurnSpeed = 720.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	float DecayRate = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	float ToleranceDegrees = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	int32 Priority = 0;

	uint8 bActive : 1 = false;
};

UENUM(BlueprintType)
enum class ECombatForgeGait : uint8
{
	Walk,
	Run,
	Sprint
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeCharacterAnimState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FVector Velocity = FVector::ZeroVector;

	/** Planar speed in cm/s before normalization. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	float PlanarSpeedCmPerSecond = 0.0f;

	/** Forward and right travel in actor space, in cm/s. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	FVector2D LocalVelocity = FVector2D::ZeroVector;

	/** World acceleration reported by Character Movement in cm/s squared. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	FVector Acceleration = FVector::ZeroVector;

	/** Actor yaw after facing requests, in degrees. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	float FacingYaw = 0.0f;

	/** True while Character Movement is on the ground. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	bool bIsGrounded = false;

	/** True while Character Movement is falling, including upward travel. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	bool bIsFalling = false;

	/** Standing gait accepted by the active movement task. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	ECombatForgeGait ApprovedGait = ECombatForgeGait::Run;

	/** Normalized speed, clamped to the range 0 to 1. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	float HorizontalSpeed = 0.0f;

	/** SquareDirection mode: right component (-1..1). AngleAndSpeed mode: movement angle relative to facing in degrees (-180..180). See ECombatForgeStrafeMode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	float StrafeDirection = 0.0f;

	/** SquareDirection mode: forward component (-1..1), speed is not encoded. AngleAndSpeed mode: normalized horizontal speed (0..1). See ECombatForgeStrafeMode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	float StrafeSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	EStrafeState StrafeState = EStrafeState::NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	float FloorDistance = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsCloseToFloor : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsMoving : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsSprinting : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsStrafing : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsCrouching : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsJumping : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bIsInAir : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 bHasMovementInput : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	uint8 IdleAnimIndex = 0;
};

/**
 * Shared runtime state object for gameplay systems (StateTree, tasks, abilities, etc.).
 * This object is owned by the character and shared by reference.
 */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class COMBATFORGE_API UCombatForgeCharacterState : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FGameplayTag CurrentStateTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	bool bWantsJump = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	bool bIsFalling = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FVector HorizontalVelocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FVector LastMovementInput = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FVector FacingDirection = FVector::ForwardVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	FVector Velocity = FVector::ZeroVector;

	/** SquareDirection mode: right component (-1..1). AngleAndSpeed mode: movement angle relative to facing in degrees (-180..180). See ECombatForgeStrafeMode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float StrafeDirection = 0.0f;

	/** SquareDirection mode: forward component (-1..1), speed is not encoded. AngleAndSpeed mode: normalized horizontal speed (0..1). See ECombatForgeStrafeMode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float StrafeSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	EStrafeDirectionType StrafeDirectionType = EStrafeDirectionType::FORWARD;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	EStrafeState StrafeState = EStrafeState::NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	FVector Acceleration = FVector::ZeroVector;

	float FacingYaw = 0.0f;
	bool bIsGrounded = false;

	/** Current player or AI request, retained across movement interruptions. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	ECombatForgeGait RequestedGait = ECombatForgeGait::Run;

	/** Held crouch request, independent of capsule clearance. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	bool bWantsCrouch = false;

	/** Standing gait accepted by the active movement task. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Movement")
	ECombatForgeGait ApprovedGait = ECombatForgeGait::Run;

	void UpdateMovementInput(const FVector2D& Axis, double ControlYaw);

	/** Camera-relative intent in world space, independent of movement permission and velocity. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	FVector2D MovementInput = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	FVector2D LookInput = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float Speed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float HorizontalSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float NormalizedHorizontalSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "Facing")
	FCombatForgeFacingRequest FacingRequest;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float FloorDistance = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsCloseToFloor : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bHasMovementInput : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bHasLookInput : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsMoving : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsSprinting : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsCrouching : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsInAir : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsJumping : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsArmed : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsLockedOn : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsStrafing : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bIsDeath : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	int32 IdleAnimIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	EHyperArmor HyperArmor = EHyperArmor::NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	float MultiplyArmor = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	uint8 bInputAccepted : 1 = false;

	/** Active runtime state tags. Mutate through AddStateTag and RemoveStateTag so overlapping owners are counted. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FGameplayTagContainer StateTags;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	/** Returns true when this call opened the tag, i.e. no other owner already held it. */
	bool AddStateTag(FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	/** Returns true when this call closed the tag, i.e. the last owner released it. */
	bool RemoveStateTag(FGameplayTag Tag);

	UFUNCTION(BlueprintPure, Category = "CombatForge|State")
	bool HasStateTag(FGameplayTag Tag, bool bExactMatch = false) const;

	/** Temporarily hides a state tag without discarding its active owner count. */
	bool SuppressStateTag(FGameplayTag Tag);

	/** Releases one suppression owner and restores the tag when its gameplay owner is still active. */
	bool UnsuppressStateTag(FGameplayTag Tag);

	/** Returns the variant reserved for the next successfully played hit reaction. */
	ECombatForgeHitReactionVariant GetNextHitReactionVariant() const { return NextHitReactionVariant; }

	/** Alternates the next hit reaction variant between V1 and V2. */
	void AdvanceHitReactionVariant();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Hit Reaction")
	ECombatForgeDirection LastHitDirection = ECombatForgeDirection::Front;

	/** Hit tag from the most recently accepted hit, exposed for StateTree conditions and Chooser evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Hit Reaction")
	FGameplayTag LastHitTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Hit Reaction")
	ECombatForgeHitReactionVariant NextHitReactionVariant = ECombatForgeHitReactionVariant::V1;

	FCombatForgeEventHandlerQueue EventHandlerQueue;
	TQueue<FGameplayTag> InputBuffer;

	/** Weapon or stance tag supplied by the equipment owner for reaction Choosers. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	FGameplayTag EquippedWeapon;

	/** Ability requested while rising in a jump. Activated by the fall task, dropped when the jump is interrupted. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "State")
	FGameplayTag DeferredFallAbilityTag;

	/** Writable from Blueprint so a hit can pull an enemy's focus; TraceTarget still re-validates it every tick. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "State")
	TObjectPtr<AActor> LockedOnTarget = nullptr;

#if WITH_EDITORONLY_DATA
	virtual void PushDebugString(const FString& DebugString) {}
#endif

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	virtual void UpdateAnimState(UPARAM(ref) FCombatForgeCharacterAnimState& AnimState);

private:
	/** Exact-tag owner counts mirrored into StateTags for StateTree, Chooser, and Blueprint queries. */
	UPROPERTY(Transient)
	TMap<FGameplayTag, int32> StateTagCounts;

	/** Exact-tag suppression counts. Suppressed tags retain owners but stay absent from StateTags. */
	UPROPERTY(Transient)
	TMap<FGameplayTag, int32> StateTagSuppressionCounts;
};
