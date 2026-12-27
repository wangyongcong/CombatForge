// Fill out your copyright notice in the Description page of Project Settings.


#include "Input/CombatForgeInputComponent.h"

#include "CombatForge.h"
#include "CombatForgeInputUtility.h"
#include "EnhancedInputComponent.h"

namespace
{
	/** Ceiling on time replayed in one frame, so a hitch cannot expire pending input wholesale. */
	constexpr double MaxCatchUpSeconds = 4.0 / 60.0;
}

UCombatForgeInputComponent::UCombatForgeInputComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatForgeInputComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UCombatForgeInputComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                               FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// DeltaTime carries the owner's time dilation, so hit stop slows input windows along with the animation.
	AccumulatorSeconds += FMath::Min(static_cast<double>(DeltaTime), MaxCatchUpSeconds);
	while (AccumulatorSeconds >= StepSeconds)
	{
		AccumulatorSeconds -= StepSeconds;
		++CurrentFrame;
		ExpirePendingEvents();
		StepInput();
	}
}

void UCombatForgeInputComponent::SetInputLogger(ICombatForgeInputLogger* InInputLogger)
{
	if (InInputLogger == nullptr)
	{
		InputLogger = nullptr;
		DebugSequenceCounter = 0;
		return;
	}

	InputLogger.SetObject(Cast<UObject>(InInputLogger));
	InputLogger.SetInterface(InInputLogger);
	ResetInputLogger();
}

void UCombatForgeInputComponent::ConsumePendingEvent(int32 Index)
{
	ConsumePendingInput(PendingEvents[Index].InputId);
}

bool UCombatForgeInputComponent::IsPending(const FCombatForgeInputEvent& Command) const
{
	return PendingEvents.ContainsByPredicate([&Command](const FCombatForgeInputEvent& Event)
	{
		return Event.InputId == Command.InputId && Event.EventTag == Command.EventTag;
	});
}

void UCombatForgeInputComponent::ConsumePendingInput(uint32 InputId)
{
	PendingEvents.RemoveAll([InputId](const FCombatForgeInputEvent& Event) { return Event.InputId == InputId; });
}

void UCombatForgeInputComponent::ClearPendingEvents()
{
	PendingEvents.Reset();
}

void UCombatForgeInputComponent::ExpirePendingEvents()
{
	PendingEvents.RemoveAll([this](const FCombatForgeInputEvent& Event)
	{
		const bool bExpired = CurrentFrame - Event.IssuedFrame > Event.BufferFrames;
		UE_CLOG(bExpired, LogCombatForge, Verbose, TEXT("Pending input expired: %s"), *Event.EventTag.ToString());
		return bExpired;
	});
}

void UCombatForgeInputComponent::EmitInputEvent(FGameplayTag EventTag, int32 BufferFrames, uint32 InputId)
{
	if (PendingEvents.Num() == MaxPendingEvents)
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("Pending input full, dropped: %s"), *PendingEvents[0].EventTag.ToString());
		PendingEvents.RemoveAt(0);
	}

	FCombatForgeInputEvent& Event = PendingEvents.AddDefaulted_GetRef();
	Event.EventTag = EventTag;
	Event.IssuedFrame = CurrentFrame;
	Event.BufferFrames = BufferFrames > 0 ? BufferFrames : DefaultBufferFrames;
	Event.InputId = InputId;

	LogInputEvent(EventTag);
	OnInputEvent.Broadcast(EventTag);
}

void UCombatForgeInputComponent::LogInputCommands(uint16 StateBits, const TArray<const FCombatForgeCommand*>& Commands)
{
	if (InputLogger.GetInterface() != nullptr && Commands.Num() > 0)
	{
		StateBits = CombatForgeInput::NormalizeStateBits(StateBits);
		InputLogger->AddCommandEntry(NextDebugSequence(), StateBits, Commands);
	}
}

void UCombatForgeInputComponent::LogInputEvent(FGameplayTag InputEvent)
{
	if (InputLogger.GetInterface() != nullptr)
	{
		InputLogger->AddEventEntry(NextDebugSequence(), InputEvent);
	}
}

void UCombatForgeInputComponent::ResetInputLogger()
{
	DebugSequenceCounter = 0;
	if (InputLogger.GetInterface() != nullptr)
	{
		InputLogger->Reset();
	}
}

int32 UCombatForgeInputComponent::NextDebugSequence()
{
	return ++DebugSequenceCounter;
}

