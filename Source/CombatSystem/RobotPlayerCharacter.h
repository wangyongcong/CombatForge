#pragma once

#include "GameplayAbilitySpecHandle.h"
#include "Framework/CombatForgeCharacter.h"
#include "Input/CombatForgeInputTypes.h"
#include "RobotPlayerCharacter.generated.h"

class UAnimSequence;
class UStateTree;
class UStateTreeComponent;

UCLASS()
class ARobotPlayerCharacter : public ACombatForgeCharacter
{
	GENERATED_BODY()

public:
	ARobotPlayerCharacter();
	virtual void NotifyControllerChanged() override;
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Input events for the player's action buttons. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<FCombatForgeInputTagBinding> Buttons;

	/** Camera and movement axes. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<FCombatForgeInputTagBinding> Axes;

	/** Full-body attacks and evasions keyed by input event. */
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TMap<FGameplayTag, TObjectPtr<UAnimSequence>> Actions;

	/** Player decision tree. */
	UPROPERTY(EditDefaultsOnly, Category = "State")
	TObjectPtr<UStateTree> PlayerTree;

	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	TObjectPtr<UStaticMeshComponent> Katana;

	UPROPERTY(VisibleAnywhere, Category = "Input")
	TObjectPtr<class UCombatForgeActionInput> ActionsInput;

	UPROPERTY(VisibleAnywhere, Category = "State")
	TObjectPtr<UStateTreeComponent> Decisions;

	FGameplayAbilitySpecHandle ActionHandle;
};
