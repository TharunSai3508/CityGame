#include "CityCameraState.h"
#include "CityCapture.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCityCameraTest, "City.Core.Camera",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCityCameraTest::RunTest(const FString& Parameters)
{
	FCityCameraState State;
	State.Yaw = 90.0;
	State.Move(FVector2D(0.0, 1000.0));
	TestTrue(TEXT("Forward follows the view direction"), State.Focus.Equals(FVector(0.0, 1000.0, 0.0), 0.01));
	State.Focus = FVector::ZeroVector;
	State.Move(FVector2D(1000.0, 0.0));
	TestTrue(TEXT("Right is to the right of the view"), State.Focus.Equals(FVector(-1000.0, 0.0, 0.0), 0.01));

	// The direction from the camera to the point under the pointer must not change while zooming.
	State = FCityCameraState();
	const FVector Ground(12000.0, -7000.0, 0.0);
	const FVector Before = (Ground - State.GetLocation()).GetSafeNormal();
	State.ZoomTowards(Ground, 0.5);
	TestTrue(TEXT("Zoom keeps the pointer on the same ground point"), (Ground - State.GetLocation()).GetSafeNormal().Equals(Before, 0.0001));
	TestEqual(TEXT("Zoom halves the distance"), State.Distance, 30000.0);

	// At the limit, zooming further must not slide the view sideways.
	State.Distance = FCityCameraState::MinDistance;
	const FVector Focus = State.Focus;
	State.ZoomTowards(Ground, 0.5);
	TestTrue(TEXT("Zoom at the limit does not move"), State.Focus.Equals(Focus, 0.01));

	State.Focus = FVector(999999.0, -999999.0, 0.0);
	State.Pitch = 200.0;
	State.Clamp(100000.0);
	TestTrue(TEXT("Focus stays on the map"), State.Focus.Equals(FVector(100000.0, -100000.0, 0.0), 0.01));
	TestEqual(TEXT("Pitch is limited"), State.Pitch, FCityCameraState::MaxPitch);

	State.Yaw = 170.0;
	FCityCameraState Target = State;
	Target.Yaw = -170.0;
	State.InterpTo(Target, 0.02, 12.0);
	TestTrue(TEXT("Yaw turns the short way"), State.Yaw > 170.0 || State.Yaw < -170.0);
	State.InterpTo(Target, 10.0, 12.0);
	TestTrue(TEXT("Yaw arrives"), FMath::Abs(FRotator::NormalizeAxis(State.Yaw - Target.Yaw)) < 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCityBenchmarkMathTest, "City.Core.BenchmarkMath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCityBenchmarkMathTest::RunTest(const FString& Parameters)
{
	double Average = 0.0;
	double Worst = 0.0;
	TestFalse(TEXT("No frames is a failure"), ACityCapture::Summarise({}, Average, Worst));

	TArray<float> Frames;
	Frames.Init(10.f, 198);
	Frames.Add(50.f);
	Frames.Add(70.f);
	TestTrue(TEXT("Frames are summarised"), ACityCapture::Summarise(Frames, Average, Worst));
	TestEqual(TEXT("Average"), Average, 10.5, 0.001);
	TestEqual(TEXT("Worst 1% is the mean of the two slowest of 200"), Worst, 60.0, 0.001);
	return true;
}

#endif
