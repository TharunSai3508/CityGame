#pragma once

#include "CoreMinimal.h"

/** Where the city camera looks from. Pure maths, so it can be tested without a world. Distances in cm, angles in degrees. */
struct CITYGAME_API FCityCameraState
{
	static constexpr double MinDistance = 1500.0;
	static constexpr double MaxDistance = 250000.0;
	static constexpr double MinPitch = 10.0;
	static constexpr double MaxPitch = 89.0;

	/** Point on the ground that the camera looks at. */
	FVector Focus = FVector::ZeroVector;
	double Yaw = 45.0;
	/** Angle below the horizon. */
	double Pitch = 45.0;
	double Distance = 60000.0;

	FRotator GetRotation() const { return FRotator(-Pitch, Yaw, 0.0); }
	FVector GetLocation() const { return Focus - GetRotation().Vector() * Distance; }

	/** Moves along the ground. X is right and Y is forward, as seen on screen. */
	void Move(const FVector2D& Amount);

	/** Scales the distance and keeps GroundPoint at the same place on screen. */
	void ZoomTowards(const FVector& GroundPoint, double Scale);

	/** Keeps the focus on the map, and the angles and distance within limits. */
	void Clamp(double HalfMapSize);

	/** Moves smoothly towards Target. Yaw takes the short way round. */
	void InterpTo(const FCityCameraState& Target, double DeltaSeconds, double Speed);
};
