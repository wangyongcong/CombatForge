// Copyright 2024, Robert Lewicki, All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionShape.h"
#include "UObject/Object.h"
#include "MeleeTraceShape.generated.h"

UCLASS(Abstract, BlueprintType, EditInlineNew, DefaultToInstanced)
class MELEETRACE_API UMeleeTraceShape : public UObject
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const;
	virtual FQuat GetRotationOffset() const;
	virtual FVector GetLocationOffset() const;
};

UCLASS()
class MELEETRACE_API UMeleeTraceShape_Line : public UMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UMeleeTraceShape_Line* MakeLineShape();
};

UCLASS()
class MELEETRACE_API UMeleeTraceShape_Sphere : public UMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;
	virtual FVector GetLocationOffset() const override;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UMeleeTraceShape_Sphere* MakeSphereShape(float Radius, const FVector& LocationOffset = FVector::ZeroVector);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float Radius = 1.0f;

	/** StationaryOverlap only. Offset in the shape's local space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FVector LocationOffset = FVector::ZeroVector;
};

UCLASS()
class MELEETRACE_API UMeleeTraceShape_Capsule : public UMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;
	virtual FQuat GetRotationOffset() const override;
	virtual FVector GetLocationOffset() const override;
	
	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UMeleeTraceShape_Capsule* MakeCapsuleShape(float Radius, float HalfHeight, const FRotator& RotationOffset, const FVector& LocationOffset = FVector::ZeroVector);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float Radius = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	float HalfHeight = 1.0f;

	/** StationaryOverlap only. Offset in the shape's local space (after RotationOffset). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FRotator RotationOffset;
};

UCLASS()
class MELEETRACE_API UMeleeTraceShape_Box : public UMeleeTraceShape
{
	GENERATED_BODY()
public:
	virtual FCollisionShape CreateCollisionShape() const override;
	virtual FQuat GetRotationOffset() const override;
	virtual FVector GetLocationOffset() const override;
	
	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static UMeleeTraceShape_Box* MakeBoxShape(const FVector& Extent, const FRotator& RotationOffset, const FVector& LocationOffset = FVector::ZeroVector);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FVector Extent;

	/** StationaryOverlap only. Offset in the shape's local space (after RotationOffset). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee Trace")
	FRotator RotationOffset;
};