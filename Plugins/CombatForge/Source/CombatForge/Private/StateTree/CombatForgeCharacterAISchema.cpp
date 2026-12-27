// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTree/CombatForgeCharacterAISchema.h"

#include "AIController.h"
#include "Framework/CombatForgeAICharacter.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

namespace CombatForgeCharacterAISchema
{
	static FLazyName CharacterStateContextName = "CharacterState";
	static FGuid CharacterStateContextGuid(0x646B0E26, 0x65CE49AF, 0x9234456B, 0xDB0643A2);
}

UCombatForgeCharacterAISchema::UCombatForgeCharacterAISchema()
{
	AIControllerClass = ACombatForgeAIController::StaticClass();
	ContextActorClass = ACombatForgeAICharacter::StaticClass();
	GetContextActorDataDesc().Struct = ContextActorClass.Get();
	ContextDataDescs[1].Struct = AIControllerClass.Get();
	CharacterStateClass = UCombatForgeCharacterState::StaticClass();
	RefreshCharacterStateContextDesc();
}

void UCombatForgeCharacterAISchema::SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const
{
	Super::SetContextData(ContextDataSetter, bLogErrors);

	ACombatForgeCharacter* ContextCharacter = nullptr;
	if (const AAIController* AIOwner = ContextDataSetter.GetComponent()->GetAIOwner())
	{
		ContextCharacter = Cast<ACombatForgeCharacter>(AIOwner->GetPawn());
	}
	else
	{
		ContextCharacter = Cast<ACombatForgeCharacter>(ContextDataSetter.GetComponent()->GetOwner());
	}

	UCombatForgeCharacterState* CharacterState = ContextCharacter != nullptr ? ContextCharacter->GetSharedCharacterState() : nullptr;
	ContextDataSetter.SetContextDataByName(CombatForgeCharacterAISchema::CharacterStateContextName, FStateTreeDataView(CharacterState));
}

bool UCombatForgeCharacterAISchema::IsExternalItemAllowed(const UStruct& InStruct) const
{
	const UClass* ExpectedCharacterStateClass = CharacterStateClass.Get() ? CharacterStateClass.Get() : UCombatForgeCharacterState::StaticClass();
	return Super::IsExternalItemAllowed(InStruct)
		|| InStruct.IsChildOf(ExpectedCharacterStateClass);
}

void UCombatForgeCharacterAISchema::PostLoad()
{
	Super::PostLoad();

	RefreshCharacterStateContextDesc();
}

#if WITH_EDITOR
void UCombatForgeCharacterAISchema::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshCharacterStateContextDesc();
}
#endif

void UCombatForgeCharacterAISchema::RefreshCharacterStateContextDesc()
{
	if (CharacterStateClass == nullptr)
	{
		CharacterStateClass = UCombatForgeCharacterState::StaticClass();
	}

	int32 CharacterStateContextIndex = INDEX_NONE;
	for (int32 Index = 0; Index < ContextDataDescs.Num(); ++Index)
	{
		const FStateTreeExternalDataDesc& Desc = ContextDataDescs[Index];
		if (Desc.Name == CombatForgeCharacterAISchema::CharacterStateContextName
#if WITH_EDITORONLY_DATA
			|| Desc.ID == CombatForgeCharacterAISchema::CharacterStateContextGuid
#endif
		)
		{
			if (CharacterStateContextIndex == INDEX_NONE)
			{
				CharacterStateContextIndex = Index;
			}
#if WITH_EDITOR
			else
			{
				ContextDataDescs.RemoveAt(Index);
				--Index;
			}
#endif
		}
	}

	if (CharacterStateContextIndex == INDEX_NONE)
	{
		ContextDataDescs.Emplace(
			CombatForgeCharacterAISchema::CharacterStateContextName,
			CharacterStateClass.Get(),
			CombatForgeCharacterAISchema::CharacterStateContextGuid);
	}
	else
	{
		ContextDataDescs[CharacterStateContextIndex].Name = CombatForgeCharacterAISchema::CharacterStateContextName;
#if WITH_EDITORONLY_DATA
		ContextDataDescs[CharacterStateContextIndex].ID = CombatForgeCharacterAISchema::CharacterStateContextGuid;
#endif
		ContextDataDescs[CharacterStateContextIndex].Struct = CharacterStateClass.Get();
	}
}
