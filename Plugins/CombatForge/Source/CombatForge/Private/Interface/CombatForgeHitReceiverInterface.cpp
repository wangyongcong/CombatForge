// Copyright Epic Games, Inc. All Rights Reserved.

#include "Interface/CombatForgeHitReceiverInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeHitReceiverInterface)

ECombatForgeHitHandleResult ICombatForgeHitReceiverInterface::OnBeforeHit_Implementation(
	const FCombatForgeHitEventPayload& HitPayload)
{
	(void)HitPayload;
	return ECombatForgeHitHandleResult::Continue;
}

void ICombatForgeHitReceiverInterface::OnAfterHit_Implementation(const FCombatForgeHitEventPayload& HitPayload)
{
	(void)HitPayload;
}
