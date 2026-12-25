#pragma once

#include "StateTreeTaskBase.h"
#include "RobotPlayerTask.generated.h"

USTRUCT()
struct FRobotPlayerTaskInstanceData
{
	GENERATED_BODY()

	bool bGuardHeld = false;
};

USTRUCT(meta = (DisplayName = "Handle Player Actions"))
struct FRobotPlayerTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FRobotPlayerTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
};
