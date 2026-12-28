#pragma once

#include "Animation/AnimInstance.h"
#include "Framework/CombatForgeCharacterState.h"
#include "RobotAnimInstance.generated.h"

UCLASS()
class URobotAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	/** Movement facts copied on the game thread for pose evaluation. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Locomotion")
	FCombatForgeCharacterAnimState Locomotion;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Speed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bAirborne = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bRising = false;

	UPROPERTY(BlueprintReadOnly, Category = "Guard")
	bool bGuarding = false;
};
