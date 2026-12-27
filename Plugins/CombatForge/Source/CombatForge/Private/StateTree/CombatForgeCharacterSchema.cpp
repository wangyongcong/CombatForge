// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTree/CombatForgeCharacterSchema.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

namespace CombatForgeCharacterSchema
{
	static FLazyName CharacterStateContextName = "CharacterState";
	static FGuid CharacterStateContextGuid(0x7BB7997E, 0xE4EC4A46, 0x9D55875A, 0xCC0F3314);
}

UCombatForgeCharacterSchema::UCombatForgeCharacterSchema()
{
	ContextActorClass = ACombatForgeCharacter::StaticClass();
	GetContextActorDataDesc().Struct = ContextActorClass.Get();
	CharacterStateClass = UCombatForgeCharacterState::StaticClass();
	RefreshCharacterStateContextDesc();
}

void UCombatForgeCharacterSchema::SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const
{
	Super::SetContextData(ContextDataSetter, bLogErrors);

	ACombatForgeCharacter* ContextCharacter = Cast<ACombatForgeCharacter>(ContextDataSetter.GetComponent()->GetOwner());
	if (ContextCharacter == nullptr)
	{
		if (const AAIController* AIOwner = ContextDataSetter.GetComponent()->GetAIOwner())
		{
			ContextCharacter = Cast<ACombatForgeCharacter>(AIOwner->GetPawn());
		}
	}

	UCombatForgeCharacterState* CharacterState = ContextCharacter != nullptr ? ContextCharacter->GetSharedCharacterState() : nullptr;
	ContextDataSetter.SetContextDataByName(CombatForgeCharacterSchema::CharacterStateContextName, FStateTreeDataView(CharacterState));
}

bool UCombatForgeCharacterSchema::IsExternalItemAllowed(const UStruct& InStruct) const
{
	const UClass* ExpectedCharacterStateClass = CharacterStateClass.Get() ? CharacterStateClass.Get() : UCombatForgeCharacterState::StaticClass();
	return Super::IsExternalItemAllowed(InStruct)
		|| InStruct.IsChildOf(ExpectedCharacterStateClass);
}

void UCombatForgeCharacterSchema::PostLoad()
{
	Super::PostLoad();

	GetContextActorDataDesc().Struct = ContextActorClass.Get() ? ContextActorClass.Get() : ACombatForgeCharacter::StaticClass();
	RefreshCharacterStateContextDesc();
}

#if WITH_EDITOR
void UCombatForgeCharacterSchema::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshCharacterStateContextDesc();
}
#endif

void UCombatForgeCharacterSchema::RefreshCharacterStateContextDesc()
{
	if (CharacterStateClass == nullptr)
	{
		CharacterStateClass = UCombatForgeCharacterState::StaticClass();
	}

	int32 CharacterStateContextIndex = INDEX_NONE;
	for (int32 Index = 0; Index < ContextDataDescs.Num(); ++Index)
	{
		const FStateTreeExternalDataDesc& Desc = ContextDataDescs[Index];
		if (Desc.Name == CombatForgeCharacterSchema::CharacterStateContextName
#if WITH_EDITORONLY_DATA
			|| Desc.ID == CombatForgeCharacterSchema::CharacterStateContextGuid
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
			CombatForgeCharacterSchema::CharacterStateContextName,
			CharacterStateClass.Get(),
			CombatForgeCharacterSchema::CharacterStateContextGuid);
	}
	else
	{
		ContextDataDescs[CharacterStateContextIndex].Name = CombatForgeCharacterSchema::CharacterStateContextName;
#if WITH_EDITORONLY_DATA
		ContextDataDescs[CharacterStateContextIndex].ID = CombatForgeCharacterSchema::CharacterStateContextGuid;
#endif
		ContextDataDescs[CharacterStateContextIndex].Struct = CharacterStateClass.Get();
	}
}
