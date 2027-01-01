#include "CityCameraState.h"

void FCityCameraState::Move(const FVector2D& Amount)
{
	Focus += FRotator(0.0, Yaw, 0.0).RotateVector(FVector(Amount.Y, Amount.X, 0.0));
}

void FCityCameraState::ZoomTowards(const FVector& GroundPoint, double Scale)
{
	const double NewDistance = FMath::Clamp(Distance * Scale, MinDistance, MaxDistance);
	const double Ratio = NewDistance / Distance;
	const FVector Offset = (Focus - GroundPoint) * Ratio;
	Focus = FVector(GroundPoint.X + Offset.X, GroundPoint.Y + Offset.Y, Focus.Z);
	Distance = NewDistance;
}

void FCityCameraState::Clamp(double HalfMapSize)
{
	Focus.X = FMath::Clamp(Focus.X, -HalfMapSize, HalfMapSize);
	Focus.Y = FMath::Clamp(Focus.Y, -HalfMapSize, HalfMapSize);
	Yaw = FRotator::NormalizeAxis(Yaw);
	Pitch = FMath::Clamp(Pitch, MinPitch, MaxPitch);
	Distance = FMath::Clamp(Distance, MinDistance, MaxDistance);
}

void FCityCameraState::InterpTo(const FCityCameraState& Target, double DeltaSeconds, double Speed)
{
	const double Alpha = 1.0 - FMath::Exp(-Speed * DeltaSeconds);
	Focus = FMath::Lerp(Focus, Target.Focus, Alpha);
	Yaw = FRotator::NormalizeAxis(Yaw + FRotator::NormalizeAxis(Target.Yaw - Yaw) * Alpha);
	Pitch = FMath::Lerp(Pitch, Target.Pitch, Alpha);
	Distance = FMath::Lerp(Distance, Target.Distance, Alpha);
}
