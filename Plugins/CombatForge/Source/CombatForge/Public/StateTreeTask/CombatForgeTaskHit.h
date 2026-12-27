// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "CombatForgeTaskHit.generated.h"

class AActor;
class ACombatForgeCharacter;
class UAnimInstance;
class UAnimMontage;
class UChooserTable;
class UCombatForgeCharacterState;
struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

USTRUCT()
struct FCombatForgeTaskHitInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Hit Event")
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(EditAnywhere, Category = "Hit Event")
	FCombatForgeHitData HitData;

	UPROPERTY(Transient)
	TObjectPtr<UAnimInstance> AnimInstance = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage = nullptr;
};

USTRUCT(meta = (DisplayName = "Hit Stagger", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskHit : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskHitInstanceData;

	FCombatForgeTaskHit();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category = "Hit Reaction")
	TObjectPtr<UChooserTable> HitReactionMontageChooser = nullptr;

	/**
	 * Enables the player-style hit reaction query: four cardinal directions, equipped weapon,
	 * and alternating V1/V2 variants. Disabled by default so existing enemy StateTrees keep
	 * their legacy eight-direction behavior.
	 */
	UPROPERTY(EditAnywhere, Category = "Hit Reaction")
	bool bUseWeaponBasedReactionVariants = false;

	/** Victim-side tag rules and scaling applied to this hit's knockback. */
	UPROPERTY(EditAnywhere, Category = "Knockback")
	FCombatForgeKnockbackConfig Knockback;

protected:
	/** Evaluates the chooser against the incoming hit query, the table's only context entry. */
	UAnimMontage* ResolveMontage(FCombatForgeHitQuery& HitQuery) const;
};
