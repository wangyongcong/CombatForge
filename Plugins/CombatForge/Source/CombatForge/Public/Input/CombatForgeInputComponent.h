// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Input/CombatForgeInputLogger.h"
#include "Input/CombatForgeInputTypes.h"
#include "CombatForgeInputComponent.generated.h"

class UEnhancedInputComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatForgeInputEventDelegate, FGameplayTag EventTag);

UCLASS(Abstract, ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatForgeInputComponent();

	virtual void BindEnhancedInput(UEnhancedInputComponent* EnhancedInputComponent) PURE_VIRTUAL(UCombatForgeInputComponent::BindEnhancedInput, );

	void SetInputLogger(ICombatForgeInputLogger* InInputLogger);
	FCombatForgeInputEventDelegate OnInputEvent;

	/** Events not yet consumed or expired, oldest first. Whether one may act now is the state machine's decision. */
	TConstArrayView<FCombatForgeInputEvent> GetPendingEvents() const { return PendingEvents; }

	/** Removes a pending event together with every other event from the same physical input. */
	void ConsumePendingEvent(int32 Index);
	bool IsPending(const FCombatForgeInputEvent& Command) const;
	void ConsumePendingInput(uint32 InputId);

	void ClearPendingEvents();

	static constexpr int32 MaxPendingEvents = 16;

	/** Input steps an event stays pending unless its command or binding overrides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (ClampMin = 1))
	int32 DefaultBufferFrames = 12;

protected:
	virtual void BeginPlay() override;
	// virtual void ResetCurrentInputEvents();
	/** Runs once per fixed input step. */
	virtual void StepInput() {}
	int32 GetInputFrame() const { return CurrentFrame; }
	uint32 AllocateInputId() { return ++LastInputId; }
	void EmitInputEvent(FGameplayTag EventTag, int32 BufferFrames, uint32 InputId);
	// void BroadcastInputEvents(const TArray<FCombatForgeInputEvent>& InputEvents) const;
	
	void LogInputCommands(uint16 StateBits, const TArray<const FCombatForgeCommand*>& Commands);
	void LogInputEvent(FGameplayTag InputEvent);
	void ResetInputLogger();
	int32 NextDebugSequence();

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UPROPERTY(Transient)
	TScriptInterface<ICombatForgeInputLogger> InputLogger;
	int32 DebugSequenceCounter = 0;

	double AccumulatorSeconds = 0.0;
	double StepSeconds = 1.0 / 60.0;

private:
	void ExpirePendingEvents();

	TArray<FCombatForgeInputEvent, TFixedAllocator<MaxPendingEvents>> PendingEvents;
	int32 CurrentFrame = 0;
	uint32 LastInputId = 0;
};
