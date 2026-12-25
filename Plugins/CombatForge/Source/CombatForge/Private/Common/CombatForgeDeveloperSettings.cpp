// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeDeveloperSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeDeveloperSettings)

#define LOCTEXT_NAMESPACE "CombatForgeDeveloperSettings"

FName UCombatForgeDeveloperSettings::GetContainerName() const
{
	return TEXT("Editor");
}

FName UCombatForgeDeveloperSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

#if WITH_EDITOR

FText UCombatForgeDeveloperSettings::GetSectionText() const
{
	return LOCTEXT("SectionText", "Combat Forge");
}

FText UCombatForgeDeveloperSettings::GetSectionDescription() const
{
	return LOCTEXT("SectionDescription", "Combat Forge editor options.");
}

#endif

#undef LOCTEXT_NAMESPACE
