// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "CombatForgeEventHandler.generated.h"

class ACombatForgeCharacter;
struct FStateTreeSharedEvent;

UENUM(BlueprintType)
enum class ECombatForgeAbilityEventBehavior : uint8
{
	Activate = 0,
	Deactivate
};

/**
 * Immutable per-state event-handler config.
 * Handlers are authored on tasks and registered into shared character state by reference while active.
 */
USTRUCT(BlueprintType, meta = (Hidden))
struct COMBATFORGE_API FCombatForgeEventHandler
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (Categories = "CombatForge.Event"))
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	bool bConsumeEvent = true;

	virtual ~FCombatForgeEventHandler() = default;

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Look", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeLookEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Look Stop", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeLookStopEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Move", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeMoveEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Move Stop", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeMoveStopEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Ability", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeAbilityEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (Categories = "GameplayAbility"))
	FGameplayTag AbilityTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	ECombatForgeAbilityEventBehavior Behavior = ECombatForgeAbilityEventBehavior::Activate;

	/**
	 * Stores the ability instead of activating it. The fall task activates it once the character starts falling.
	 * A later deferred input replaces the stored one.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "Behavior == ECombatForgeAbilityEventBehavior::Activate"))
	bool bDeferUntilFall = false;

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Gameplay Event", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeGameplayEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	/** Gameplay event sent directly to the character's ability system component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (Categories = "CombatForge.Event"))
	FGameplayTag GameplayEventTag;

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Buffered Input", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeBufferedInputEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

/**
 * Swallows incoming hit events so no state can transition on them while the owning task runs,
 * which keeps a reaction from being interrupted or restarted by further hits.
 * Register on CombatForge.Event.Hit. Damage, posture and impact cues are unaffected: they are
 * already applied by the time the event is sent, so only the state change is blocked.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Event Hit Lock", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeHitLockEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	/**
	 * Hit tags that still reach StateTree transitions and the owning task. Parent tags match their
	 * children, so HitReaction.Magic passes every magic subtype.
	 * Leave empty to swallow every hit.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (Categories = "HitReaction"))
	FGameplayTagContainer PassThroughTags;

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Event Lock On", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeLockOnEventHandler : public FCombatForgeEventHandler
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On", meta = (ClampMin = "0.0"))
	float MaxLockOnDistance = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock On", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float LockOnConeAngleDegrees = 120.0f;

	virtual bool OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const override;
};
