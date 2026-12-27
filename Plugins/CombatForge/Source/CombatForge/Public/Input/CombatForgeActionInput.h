// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CombatForgeInputComponent.h"
#include "CombatForgeActionInput.generated.h"

class UEnhancedInputComponent;
struct FInputActionInstance;
class ACombatForgeCharacter;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeActionInput : public UCombatForgeInputComponent
{
	GENERATED_BODY()

public:
	UCombatForgeActionInput();
	
	virtual void BindEnhancedInput(UEnhancedInputComponent* EnhancedInputComponent) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool HasMovementAxis() const { return MovementAxis.IsSet(); }
	
	void SetInputActionBinding(const UInputAction* InputAction, const FGameplayTag& EventTag);
	void ClearInputActionBindings();
	bool TriggerInputAction(const UInputAction* InputAction);
	bool IsStartedTagActive(FGameplayTag Tag) const;
	bool IsStartedTagActiveOrRecentlyReleased(FGameplayTag Tag, float GraceSeconds) const;

protected:
	virtual void BeginPlay() override;

	bool EmitBoundInputEvent(const UInputAction* InputAction, ETriggerEvent TriggerEvent);

	UPROPERTY(BlueprintReadOnly, Category = "Combat|Input")
	TObjectPtr<ACombatForgeCharacter> OwnerCharacter;
	
public:
	/** Event.Move and Event.Look sample axes for StateTree. Input.Move and Input.Look apply directly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TArray<FCombatForgeInputTagBinding> InputDirectionBindings;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	TArray<FCombatForgeInputTagBinding> InputActionBindings;

private:
	TOptional<FVector2D> MovementAxis;
	TOptional<FVector2D> LookAxis;

	void HandleAxis(const FInputActionInstance& Action, bool bMove);
	void HandleInputMove(const FInputActionValue& Value);
	void HandleInputLook(const FInputActionValue& Value);
	void HandleInputAction(const FInputActionInstance& ActionInstance);
	void HandleInputCompleted(const FInputActionInstance& ActionInstance);
	void HandleInputCanceled(const FInputActionInstance& ActionInstance);
};
