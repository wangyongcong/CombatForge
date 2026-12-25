#pragma once

#include "Animation/AnimInstance.h"
#include "RobotAnimInstance.generated.h"

UCLASS()
class URobotAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Speed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bAirborne = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bRising = false;

	UPROPERTY(BlueprintReadOnly, Category = "Guard")
	bool bGuarding = false;
};
