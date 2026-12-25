// Copyright 2024, Robert Lewicki, All rights reserved.

#include "MeleeTraceCommon.h"

DEFINE_LOG_CATEGORY(LogMeleeTrace);

uint32 MeleeTrace::CalculateNewTraceHash()
{
	static uint32 Hash = INVALID_HASH;
	if (Hash == MAX_uint32)
	{
		Hash = INVALID_HASH;
	}

	++Hash;
	return Hash;
}
