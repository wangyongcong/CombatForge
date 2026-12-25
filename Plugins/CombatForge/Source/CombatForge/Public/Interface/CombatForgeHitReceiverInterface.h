// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Common/CombatForgeHitTypes.h"
#include "UObject/Interface.h"
#include "CombatForgeHitReceiverInterface.generated.h"

UINTERFACE(BlueprintType)
class COMBATFORGE_API UCombatForgeHitReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

class COMBATFORGE_API ICombatForgeHitReceiverInterface
{
	GENERATED_BODY()

public:
	/** Called before ASC hit processing. Return Consume to stop the hit before damage/effects are applied. */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "CombatForge|Hit")
	ECombatForgeHitHandleResult OnBeforeHit(const FCombatForgeHitEventPayload& HitPayload);
	virtual ECombatForgeHitHandleResult OnBeforeHit_Implementation(const FCombatForgeHitEventPayload& HitPayload);

	/** Called after optional ASC hit processing so this actor can react to the final hit payload. */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "CombatForge|Hit")
	void OnAfterHit(const FCombatForgeHitEventPayload& HitPayload);
	virtual void OnAfterHit_Implementation(const FCombatForgeHitEventPayload& HitPayload);
};
