// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeCharacter.h"
#include "CombatForgePlayerCharacter.generated.h"

class UCombatForgeTargetSensorComponent;
struct FInputActionValue;

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgePlayerCharacter : public ACombatForgeCharacter
{
	GENERATED_BODY()

public:
	ACombatForgePlayerCharacter(const FObjectInitializer& ObjectInitializer);
	virtual void PostInitializeComponents() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Parry")
	void SetParryWindowActive(bool bActive);

	/** Enables or disables the Blueprint-owned parry collision volume. */
	UFUNCTION(BlueprintImplementableEvent, Category = "CombatForge|Parry")
	void SetParryVolumeEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Targeting")
	UCombatForgeTargetSensorComponent* GetTargetSensorComponent() const
	{
		return TargetSensor;
	}

	virtual UStateTreeComponent* GetStateTreeComponent() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	TObjectPtr<UStateTreeComponent> StateTree;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	TObjectPtr<UCombatForgeTargetSensorComponent> TargetSensor;

private:
	void SendAxisEvent(const FInputActionValue& Value, FGameplayTag Tag);
};
