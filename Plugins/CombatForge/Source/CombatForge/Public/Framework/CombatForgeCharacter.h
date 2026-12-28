// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Ability/CombatForgeAbilitySet.h"
#include "AbilitySystemInterface.h"
#include "Common/CombatForgeTypes.h"
#include "GameplayEffectTypes.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "Interface/CombatForgeHitReceiverInterface.h"
#include "Interface/CombatForgeTargetableInterface.h"
#include "Components/StateTreeComponent.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StructUtils/StructView.h"
#include "CombatForgeCharacter.generated.h"

class UCombatForgeInputComponent;
class UCombatForgeCharacterState;
class UCombatForgeAbilitySet;
class UCombatForgeGameplayAbility;
class UCombatForgeAttributeSet;
class UAbilitySystemComponent;
class UGameplayEffect;
class UCombatForgeTimeDilationComponent;
class UMotionWarpingComponent;
class ACombatForgeCharacter;

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatForgeCharacterDeathDelegate, ACombatForgeCharacter*);

struct FCombatForgeHitHandler
{
	TWeakObjectPtr<UCombatForgeGameplayAbility> Ability;
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeGaitSettings
{
	GENERATED_BODY()

	/** Use gait limits relative to the GAS Walk Speed attribute as the run speed. */
	UPROPERTY(EditAnywhere, Category = "Movement")
	bool bEnabled = false;

	/** Walking speed in cm/s before GAS modifiers. */
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float WalkSpeed = 165.0f;

	/** Sprint speed in cm/s before GAS modifiers. */
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float SprintSpeed = 540.0f;

	/** Minimum forward input required to sprint. */
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0", ClampMax = "1"))
	float SprintThreshold = 0.6f;

	/** Crouch speed limit in cm/s before slows. */
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float CrouchSpeed = 130.0f;
};

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeCharacter : public ACharacter
	, public IAbilitySystemInterface
	, public ICombatForgeHitReceiverInterface
	, public ICombatForgeTargetableInterface
	, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	ACombatForgeCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	const UCombatForgeCharacterState& GetCharacterState() const { return *SharedCharacterState; }

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	void SetCurrentStateTag(FGameplayTag InStateTag) { SharedCharacterState->CurrentStateTag = InStateTag; }

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	void SetWantsJump(bool bInWantsJump) { SharedCharacterState->bWantsJump = bInWantsJump; }

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	void SetCharacterStateCrouching(bool bInIsCrouching);

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual ECombatForgeHitHandleResult OnBeforeHit_Implementation(const FCombatForgeHitEventPayload& HitPayload) override;
	virtual void OnAfterHit_Implementation(const FCombatForgeHitEventPayload& HitPayload) override;
	virtual bool CanBeTargetedBy_Implementation(const AActor* SourceActor) const override;
	void NotifyDeath();
	FCombatForgeCharacterDeathDelegate& GetDeathDelegate() { return DeathDelegate; }

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Team")
	ECombatForgeTeamId GetCombatTeamId() const
	{
		return TeamId;
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Ability")
	void AddAbilitySet(const UCombatForgeAbilitySet* AbilitySet);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Ability")
	void RemoveAbilitySet(const UCombatForgeAbilitySet* AbilitySet);

	/** Registers an ability to process incoming hits. Each ability can register only once. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit")
	void RegisterHitHandler(UCombatForgeGameplayAbility* Ability);

	/** Unregisters an ability from incoming-hit processing. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit")
	void UnregisterHitHandler(UCombatForgeGameplayAbility* Ability);

	ECombatForgeHitHandleResult ProcessHitHandlers(const FCombatForgeHitEventPayload& HitPayload);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "CombatForge|Defense")
	void SetInvulnerable(bool bInvulnerable);
	virtual void SetInvulnerable_Implementation(bool bInvulnerable);

	UCombatForgeInputComponent* GetCombatInput() const { return CombatInput; }

	inline UCombatForgeCharacterState* GetSharedCharacterState() const
	{
		return SharedCharacterState;
	}

	inline UCombatForgeAttributeSet* GetAttributeSet() const
	{
		return AttributeSet;
	}

	inline UCombatForgeTimeDilationComponent* GetTimeDilationComponent() const
	{
		return TimeDilationComponent;
	}

	inline UMotionWarpingComponent* GetMotionWarpingComponent() const
	{
		return MotionWarpingComponent;
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Facing")
	bool RequestFacing(const FCombatForgeFacingRequest& Request);
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Facing")
	void ClearFacingRequest(FGameplayTag SourceTag);

	/** Remembers the attacker behind a knockdown so the reaction can be oriented when it starts. */
	void SetKnockdownSource(AActor* SourceActor);

	/**
	 * Orients the character so the knockdown carries it away from the last knockdown attacker.
	 * Faces the attacker when it is in front or to the side, for the backward knockdown, and turns
	 * away from it when it is behind, for the forward knockdown. Returns true when hit from behind.
	 */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Facing")
	bool FaceKnockdownSource();

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Movement")
	void SetStrafeMovementMode(bool bStrafeEnabled);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Movement")
	void SetLockOnMovementMode(bool bLockOnEnabled, AActor* Target = nullptr);

	/** Optional standing gaits and crouch limit for ground movement. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	FCombatForgeGaitSettings GaitSettings;

	void ApplyGaitRequest(ECombatForgeGait Request, bool bAllowSprint);
	void ResolveMaxWalkSpeed(float MaxWalkSpeed);
	void ResolveMaxWalkSpeed();

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	virtual UStateTreeComponent* GetStateTreeComponent() const;

	/** Sends a gameplay tag as an event to this character's StateTree. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|State", meta = (Categories = "GameplayEvent"))
	void SendGameplayEventToStateTree(FGameplayTag EventTag) const;

	inline void SendEvent(FGameplayTag Event, const FConstStructView Payload = FConstStructView(), const FName Origin = FName()) const
	{
		if (UStateTreeComponent* StateTreeComponent = GetStateTreeComponent())
		{
			StateTreeComponent->SendStateTreeEvent(Event, Payload, Origin);
		}
	}

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Input")
	TObjectPtr<UCombatForgeInputComponent> CombatInput;

	bool bStateTreeDrivesMovementInput = false;

	virtual void UpdateCharacterState(float DeltaSeconds);
	void ApplyFacingRequest(float DeltaSeconds);
	void ApplyLockOnRotation(float DeltaSeconds);
	void GrantAbilitySet(const UCombatForgeAbilitySet* AbilitySet);
	void RemoveGrantedAbilitySet(const UCombatForgeAbilitySet* AbilitySet);
	void OnWalkSpeedChanged(const FOnAttributeChangeData& Data);
	/** Updates StrafeSpeed, StrafeDirection, StrafeDirectionType and StrafeState while strafing, according to StrafeMode. */
	void UpdateStrafeParams(const FVector& HorizontalVelocity, float HorizontalSpeed, float NormalizedSpeed);
	/** Direction mapped onto the unit square. X = forward component, Y = right component, both -1..1. */
	static FVector2D CalculateSquareStrafe(float ForwardDot, float RightDot);
	/** X = horizontal speed normalized by MaxAnimStrafeSpeed (0..1), Y = movement angle relative to facing in degrees. */
	FVector2D CalculateAngleStrafe(float AngleDegrees, float HorizontalSpeed, float NormalizedSpeed) const;
	/** Classifies a movement angle relative to facing (degrees, positive = right) into eight sectors. */
	static EStrafeDirectionType ClassifyStrafeDirection(float AngleDegrees);
	//EStrafeState CalculateStrafeState(const FVector2D& InStrafe);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText CharacterName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team")
	ECombatForgeTeamId TeamId = ECombatForgeTeamId::NeutralNpc;

	/**
	 * Fastest the character moves while strafing, in cm per second. Effects that lower Walk Speed below its
	 * base value scale this cap down by the same ratio; effects that raise Walk Speed do not raise it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float MaxStrafeSpeed = 220.0f;

	/** Constant yaw turn speed, in degrees per second, used to face the target while locked on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float LockOnTurnSpeed = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.0"))
	float MaxAnimWalkSpeed = 420.0f;

	/** Horizontal speed that maps to StrafeSpeed 1. Only used when StrafeMode is AngleAndSpeed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.0"))
	float MaxAnimStrafeSpeed = 220.0f;

	/** How StrafeSpeed and StrafeDirection are computed while strafing. Must match the strafe blend space layout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	ECombatForgeStrafeMode StrafeMode = ECombatForgeStrafeMode::SquareDirection;

	/** Shared gameplay state object used by StateTree and other gameplay systems. */
	UPROPERTY(VisibleAnywhere, Transient, BlueprintReadOnly, Instanced, Category = "State")
	TObjectPtr<UCombatForgeCharacterState> SharedCharacterState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UCombatForgeAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Time Dilation")
	TObjectPtr<UCombatForgeTimeDilationComponent> TimeDilationComponent;

	/** Drives root motion warping for montages that contain motion warping notifies. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Motion Warp")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TSubclassOf<UGameplayEffect> StartupAttributesEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<const UCombatForgeAbilitySet> InitialAbilitySet;

	UPROPERTY(Transient)
	TArray<FCombatForgeGrantedAbilitySet> GrantedAbilitySets;

private:
	FCombatForgeCharacterDeathDelegate DeathDelegate;
	TWeakObjectPtr<AActor> KnockdownSource;
	TArray<FCombatForgeHitHandler> HitHandlers;
	int32 HitHandlerProcessDepth = 0;
	bool bHasInvalidHitHandlers = false;

};
