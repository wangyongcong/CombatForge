// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InputAction.h"
#include "CombatForgeInputTypes.generated.h"

UENUM(meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ECombatForgeInputToken : int32
{
	None = 0,

	Up = 1 << 0,
	Down = 1 << 1,
	Forward = 1 << 2,
	Back = 1 << 3,

	X = 1 << 8,
	Y = 1 << 9,
	Z = 1 << 10,
	A = 1 << 11,
	B = 1 << 12,
	C = 1 << 13
};
ENUM_CLASS_FLAGS(ECombatForgeInputToken);

UENUM(BlueprintType)
enum class ECombatForgeInputButton : uint8
{
	None = 0,
	X,
	Y,
	Z,
	A,
	B,
	C
};

namespace CombatForgeInput
{
	static constexpr uint16 DirectionMask =
		static_cast<uint16>(ECombatForgeInputToken::Up) |
		static_cast<uint16>(ECombatForgeInputToken::Down) |
		static_cast<uint16>(ECombatForgeInputToken::Forward) |
		static_cast<uint16>(ECombatForgeInputToken::Back);
}

UENUM()
enum class ECombatForgeCommandElementMatchKind : uint8
{
	Press = 0,
	Held,
	Release
};

USTRUCT()
struct FCombatForgeCommandElement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Combat|Input", meta = (Bitmask, BitmaskEnum = "/Script/CombatForge.ECombatForgeInputToken"))
	int32 RequiredMask = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input", meta = (Bitmask, BitmaskEnum = "/Script/CombatForge.ECombatForgeInputToken"))
	int32 AcceptedMask = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	ECombatForgeCommandElementMatchKind MatchKind = ECombatForgeCommandElementMatchKind::Press;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	int32 MinHeldFrames = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	bool bStrictAfterPrevious = false;
};

USTRUCT()
struct FCombatForgeCommand
{
	GENERATED_BODY()
	
	static constexpr int32 MaxElementCount = 255;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	int32 Id = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	FString DisplayName;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	FString CommandString;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, Category = "Combat|Input", meta = (ClampMin = 1))
	int32 InputWindowFrames = 20;

	/** Input steps this command stays pending for the state machine. 0 uses the input component's default. */
	UPROPERTY(EditAnywhere, Category = "Input", meta = (ClampMin = 0))
	int32 BufferFrames = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, Category = "Combat|Input")
	TArray<FCombatForgeCommandElement> Elements;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Compile")
	int32 CompiledVersion = 0;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Compile")
	uint32 CompiledSourceHash = 0;
};

USTRUCT(BlueprintType)
struct FCombatForgeInputEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	FGameplayTag EventTag;

	/** Input step the event was emitted on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	int32 IssuedFrame = 0;

	/** Input steps the event stays pending. */
	int32 BufferFrames = 0;

	/** Events sharing an id are alternative readings of one physical input; consuming one consumes them all. */
	uint32 InputId = 0;
};

USTRUCT()
struct FCombatForgeCompileMessage
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input")
	bool bIsError = true;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input")
	int32 CommandId = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input")
	FString Message;
};

USTRUCT(BlueprintType)
struct FCombatForgeInputButtonBinding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	ECombatForgeInputButton Button = ECombatForgeInputButton::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	TObjectPtr<UInputAction> InputAction = nullptr;
};

USTRUCT(BlueprintType)
struct FCombatForgeInputTagBinding
{
	GENERATED_BODY()

	/** Sent when the input is pressed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	FGameplayTag EventTag;

	/** Optional. Sent when the input is released. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	FGameplayTag CompletedTag;

	/** Optional. Sent when the input is interrupted before its trigger completes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	FGameplayTag CanceledTag;

	/** Input steps these events stay pending for the state machine. 0 uses the input component's default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (ClampMin = 0))
	int32 BufferFrames = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input")
	TObjectPtr<UInputAction> InputAction = nullptr;

	bool bHeld = false;
	int32 ReleaseFrame = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct FCombatForgeInputRuntimeSettings
{
	GENERATED_BODY()

	/** Input steps per second. Every command window is counted in these steps, not render frames. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input", meta = (ClampMin = 15, ClampMax = 240))
	int32 StepsPerSecond = 60;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input", meta = (ClampMin = 8, ClampMax = 256))
	int32 BufferCapacity = 64;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input", meta = (ClampMin = 1, ClampMax = 300))
	int32 DefaultInputWindowFrames = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Input", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DirectionDeadZone = 0.35f;
};

UENUM()
enum class ECombatForgeInputDisplayTokenKind : uint8
{
	Direction = 0,
	Button,
	Text
};

USTRUCT()
struct FCombatForgeInputDisplayToken
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	ECombatForgeInputDisplayTokenKind Kind = ECombatForgeInputDisplayTokenKind::Text;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	FString Text;
};

USTRUCT()
struct FCombatForgeInputLogEntry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	int32 Sequence = 0;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	uint16 StateBits = 0;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	TArray<FCombatForgeInputDisplayToken> Tokens;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	FString DisplayText;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Input|Debug")
	TArray<FString> MatchedCommandNames;
};
