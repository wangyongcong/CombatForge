// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskDebugVisual.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Kismet/KismetSystemLibrary.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskDebugVisual)

FCombatForgeTaskDebugVisual::FCombatForgeTaskDebugVisual()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskDebugVisual::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	const FVector Start = Character->GetActorLocation() + WorldOffset;
	const FVector MoveInput(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f);
	const FVector End = Start + MoveInput * LineLengthScale;
	const FLinearColor DebugColor = CharacterState->bHasMovementInput ? ActiveColor : InactiveColor;
	if (CharacterState->bHasMovementInput)
	{
		const FVector Direction = MoveInput.GetSafeNormal2D();
		const FVector ArrowBack = -Direction;
		const FVector ArrowSide(-Direction.Y, Direction.X, 0.0f);
		const FVector ArrowHeadOffsetA = (ArrowBack + ArrowSide).GetSafeNormal2D() * ArrowHeadLength;
		const FVector ArrowHeadOffsetB = (ArrowBack - ArrowSide).GetSafeNormal2D() * ArrowHeadLength;

		UKismetSystemLibrary::DrawDebugLine(
			Character,
			Start,
			End,
			DebugColor,
			0.0f,
			LineThickness,
			EDrawDebugSceneDepthPriorityGroup::Foreground);

		UKismetSystemLibrary::DrawDebugLine(
			Character,
			End,
			End + ArrowHeadOffsetA,
			DebugColor,
			0.0f,
			LineThickness,
			EDrawDebugSceneDepthPriorityGroup::Foreground);

		UKismetSystemLibrary::DrawDebugLine(
			Character,
			End,
			End + ArrowHeadOffsetB,
			DebugColor,
			0.0f,
			LineThickness,
			EDrawDebugSceneDepthPriorityGroup::Foreground);
	}
	else
	{
		UKismetSystemLibrary::DrawDebugLine(
			Character,
			Start,
			End,
			DebugColor,
			0.0f,
			LineThickness,
			EDrawDebugSceneDepthPriorityGroup::Foreground);
	}

	if (bDrawText)
	{
		const FString DebugText = FString::Printf(TEXT("MoveInput: %s"), *CharacterState->MovementInput.ToString());
		UKismetSystemLibrary::DrawDebugString(
			Character,
			Start + FVector(0.0f, 0.0f, TextZOffset),
			DebugText,
			Character,
			DebugColor,
			0.0f);
	}

	return EStateTreeRunStatus::Running;
}
