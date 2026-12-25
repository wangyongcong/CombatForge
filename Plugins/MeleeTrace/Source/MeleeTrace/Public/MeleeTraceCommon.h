// Copyright 2024, Robert Lewicki, All rights reserved.

#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMeleeTrace, Log, All);

namespace MeleeTrace
{
	constexpr uint32 INVALID_HASH = 0;

	/** Returns the next trace identity. Monotonic; never returns INVALID_HASH. */
	uint32 CalculateNewTraceHash();
}
