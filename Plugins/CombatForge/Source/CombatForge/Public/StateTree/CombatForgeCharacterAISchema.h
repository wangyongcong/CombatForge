// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeAIComponentSchema.h"
#include "CombatForgeCharacterAISchema.generated.h"

class UCombatForgeCharacterState;
struct FPropertyChangedChainEvent;

/**
 * CombatForge AI StateTree schema.
 * Adds the owning character's shared CharacterState as StateTree context data.
 */
UCLASS(BlueprintType, EditInlineNew, meta = (DisplayName = "Combat Forge Character AI", CommonSchema))
class COMBATFORGE_API UCombatForgeCharacterAISchema : public UStateTreeAIComponentSchema
{
	GENERATED_BODY()

public:
	UCombatForgeCharacterAISchema();
	virtual void SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const override;
	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

protected:
	virtual bool IsExternalItemAllowed(const UStruct& InStruct) const override;

	UPROPERTY(EditAnywhere, Category = "Defaults", NoClear)
	TSubclassOf<UCombatForgeCharacterState> CharacterStateClass;

private:
	void RefreshCharacterStateContextDesc();
};
