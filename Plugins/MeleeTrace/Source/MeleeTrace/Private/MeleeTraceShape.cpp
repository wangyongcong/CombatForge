// Copyright 2024, Robert Lewicki, All rights reserved.

#include "MeleeTraceShape.h"

FCollisionShape UMeleeTraceShape::CreateCollisionShape() const
{
	unimplemented();
	return FCollisionShape();
}

FQuat UMeleeTraceShape::GetRotationOffset() const
{
	return FQuat::Identity;
}

FVector UMeleeTraceShape::GetLocationOffset() const
{
	return FVector::ZeroVector;
}

FCollisionShape UMeleeTraceShape_Line::CreateCollisionShape() const
{
	return FCollisionShape();
}

UMeleeTraceShape_Line* UMeleeTraceShape_Line::MakeLineShape()
{
	auto* NewShape = NewObject<UMeleeTraceShape_Line>();
	return NewShape;
}

FCollisionShape UMeleeTraceShape_Sphere::CreateCollisionShape() const
{
	return FCollisionShape::MakeSphere(Radius);
}

FVector UMeleeTraceShape_Sphere::GetLocationOffset() const
{
	return LocationOffset;
}

UMeleeTraceShape_Sphere* UMeleeTraceShape_Sphere::MakeSphereShape(float Radius, const FVector& LocationOffset)
{
	auto* NewShape = NewObject<UMeleeTraceShape_Sphere>();
	NewShape->Radius = Radius;
	NewShape->LocationOffset = LocationOffset;
	return NewShape;
}

FCollisionShape UMeleeTraceShape_Capsule::CreateCollisionShape() const
{
	return FCollisionShape::MakeCapsule(Radius, HalfHeight);
}

FQuat UMeleeTraceShape_Capsule::GetRotationOffset() const
{
	return RotationOffset.Quaternion();
}

FVector UMeleeTraceShape_Capsule::GetLocationOffset() const
{
	return LocationOffset;
}

UMeleeTraceShape_Capsule* UMeleeTraceShape_Capsule::MakeCapsuleShape(float Radius,
	float HalfHeight,
	const FRotator& RotationOffset,
	const FVector& LocationOffset)
{
	auto* NewShape = NewObject<UMeleeTraceShape_Capsule>();
	NewShape->Radius = Radius;
	NewShape->HalfHeight = HalfHeight;
	NewShape->RotationOffset = RotationOffset;
	NewShape->LocationOffset = LocationOffset;
	return NewShape;
}

FCollisionShape UMeleeTraceShape_Box::CreateCollisionShape() const
{
	return FCollisionShape::MakeBox(Extent);
}

FQuat UMeleeTraceShape_Box::GetRotationOffset() const
{
	return RotationOffset.Quaternion();
}

FVector UMeleeTraceShape_Box::GetLocationOffset() const
{
	return LocationOffset;
}

UMeleeTraceShape_Box* UMeleeTraceShape_Box::MakeBoxShape(const FVector& Extent,
	const FRotator& RotationOffset,
	const FVector& LocationOffset)
{
	auto* NewShape = NewObject<UMeleeTraceShape_Box>();
	NewShape->Extent = Extent;
	NewShape->RotationOffset = RotationOffset;
	NewShape->LocationOffset = LocationOffset;
	return NewShape;
}
