#pragma once

#include "CoreMinimal.h"
#include "CityCameraState.h"
#include "GameFramework/Actor.h"
#include "CityCapture.generated.h"

class ACityTestScene;

/**
 * Runs without a player, then quits.
 *   -CityBenchmark             fly a fixed path by day and by night and write a JSON result
 *   -CityBenchmarkSeconds=60   length of each flight
 *   -CityScreenshots           save the 6 standard views at 4 times of day
 *   -CityOutput=<path>         JSON file, or folder for screenshots
 */
UCLASS()
class CITYGAME_API ACityCapture : public AActor
{
	GENERATED_BODY()

public:
	ACityCapture();

	static bool IsRequested();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Average, and the mean of the slowest 1% of frames (at least one). Returns false for no frames. */
	static bool Summarise(TArray<float> FrameMs, double& OutAverage, double& OutWorst1Percent);

private:
	struct FPass
	{
		const TCHAR* Name = TEXT("");
		float Hour = 13.f;
		TArray<float> FrameMs;
		TArray<float> GpuMs;
		int32 MaxDrawCalls = 0;
	};

	void TickBenchmark();
	void TickScreenshots();
	bool WriteBenchmark() const;
	void View(const FCityCameraState& State) const;
	void Finish(bool bSuccess);

	UPROPERTY(Transient)
	TObjectPtr<ACityTestScene> Scene;

	TArray<FPass> Passes;
	FString Output;
	double PhaseStart = 0.0;
	double LastFrame = 0.0;
	double Seconds = 60.0;
	double HalfMap = 100000.0;
	int32 Step = 0;
	int32 FramesInStep = 0;
	bool bScreenshots = false;
	bool bWarmingUp = true;
	bool bFinished = false;
};
