#include "RobotPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

void ARobotPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalPlayerController())
	{
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())->AddMappingContext(Mapping, 0);
	}
}
