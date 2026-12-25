#include "RobotActionAbility.h"
#include "RobotPlayerCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"

URobotActionAbility::URobotActionAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void URobotActionAbility::ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ARobotPlayerCharacter* Player = CastChecked<ARobotPlayerCharacter>(ActorInfo->AvatarActor.Get());
	UAnimInstance* Anim = Player->GetMesh()->GetAnimInstance();
	UAnimSequence* Clip = Player->Actions.FindChecked(Player->GetCharacterState().CurrentStateTag);
	UAnimMontage* Montage = Anim->PlaySlotAnimationAsDynamicMontage(Clip, TEXT("DefaultSlot"), 0.08f, 0.15f);
	if (!Montage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	FOnMontageEnded Ended;
	Ended.BindUObject(this, &ThisClass::OnEnded);
	Anim->Montage_SetEndDelegate(Ended, Montage);
}

void URobotActionAbility::OnEnded(UAnimMontage* Montage, bool bInterrupted)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bInterrupted);
}
