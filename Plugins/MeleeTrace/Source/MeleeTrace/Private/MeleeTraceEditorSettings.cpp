// Copyright 2023, Robert Lewicki, All rights reserved.

#include "MeleeTraceEditorSettings.h"

#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/ConfigUtilities.h"

void UMeleeTraceEditorSettings::PostInitProperties()
{
#if WITH_EDITOR
	if (IsTemplate())
	{
		UE::ConfigUtilities::ApplyCVarSettingsFromIni(
			TEXT("/Script/MeleeTrace.MeleeTraceEditorSettings"),
			*GEditorPerProjectIni,
			ECVF_SetByProjectSetting);
	}
#endif

	Super::PostInitProperties();
}
