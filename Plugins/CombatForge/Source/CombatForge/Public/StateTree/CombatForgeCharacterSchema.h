// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if __has_include("StateTreeComponentSchema.h")
#include "StateTreeComponentSchema.h"
#elif __has_include("Components/StateTreeComponentSchema.h")
#include "Components/StateTreeComponentSchema.h"
#endif

#include "CombatForgeCharacterSchema.generated.h"

class UCombatForgeCharacterState;
struct FPropertyChangedChainEvent;

/**
 * CombatForge StateTree schema.
 * Context actor is constrained to ACombatForgeCharacter and character state is expected to be
 * bound from ACombatForgeCharacter::SharedCharacterState.
 */
UCLASS(BlueprintType, EditInlineNew, meta = (DisplayName = "Combat Forge Character State", CommonSchema))
class COMBATFORGE_API UCombatForgeCharacterSchema : public UStateTreeComponentSchema
{
	GENERATED_BODY()

public:
	UCombatForgeCharacterSchema();

protected:
	virtual void SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const override;
	virtual bool IsExternalItemAllowed(const UStruct& InStruct) const override;
	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(EditAnywhere, Category = "Defaults", NoClear)
	TSubclassOf<UCombatForgeCharacterState> CharacterStateClass;

private:
	void RefreshCharacterStateContextDesc();
};
