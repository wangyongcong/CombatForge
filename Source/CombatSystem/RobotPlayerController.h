#pragma once

#include "Framework/CombatForgeController.h"
#include "RobotPlayerController.generated.h"

UCLASS()
class ARobotPlayerController : public ACombatForgeController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	/** Keyboard, mouse and gamepad controls for the playground. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<class UInputMappingContext> Mapping;
};
