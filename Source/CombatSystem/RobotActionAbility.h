#pragma once

#include "Abilities/GameplayAbility.h"
#include "RobotActionAbility.generated.h"

UCLASS()
class URobotActionAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	URobotActionAbility();
	virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	void OnEnded(UAnimMontage* Montage, bool bInterrupted);
};
