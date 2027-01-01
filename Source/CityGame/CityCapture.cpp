#include "CityCapture.h"

#include "CityCameraPawn.h"
#include "CityGame.h"
#include "CityPlayerController.h"
#include "CityTestScene.h"
#include "CityTierAsset.h"
#include "CityTierSubsystem.h"
#include "DynamicRHI.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHIStats.h"
#include "UnrealClient.h"

namespace
{
	constexpr double WarmUpSeconds = 8.0;
	constexpr int32 SettleFrames = 45;
	constexpr float Hours[] = { 7.f, 13.f, 18.75f, 22.f };
	const TCHAR* HourNames[] = { TEXT("0700"), TEXT("1300"), TEXT("1845"), TEXT("2200") };

	FCityCameraState MakeView(double X, double Y, double Yaw, double Pitch, double Distance)
	{
		FCityCameraState State;
		State.Focus = FVector(X, Y, 0.0);
		State.Yaw = Yaw;
		State.Pitch = Pitch;
		State.Distance = Distance;
		return State;
	}

	/** The six standard cameras. Keep them fixed, so that stages can be compared. */
	TArray<FCityCameraState> StandardViews()
	{
		return {
			MakeView(0, 0, 45, 35, 160000),			// whole city
			MakeView(0, 0, 20, 25, 60000),			// centre skyline
			MakeView(10000, 0, 90, 12, 9000),		// street level
			MakeView(40000, 30000, 200, 40, 30000),	// middle district
			MakeView(70000, -60000, 140, 30, 25000),	// edge of the city
			MakeView(0, 0, 0, 85, 50000) };			// from above
	}
}

ACityCapture::ACityCapture()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

bool ACityCapture::IsRequested()
{
	return FParse::Param(FCommandLine::Get(), TEXT("CityBenchmark")) || FParse::Param(FCommandLine::Get(), TEXT("CityScreenshots"));
}

void ACityCapture::BeginPlay()
{
	Super::BeginPlay();
	bScreenshots = FParse::Param(FCommandLine::Get(), TEXT("CityScreenshots"));
	FParse::Value(FCommandLine::Get(), TEXT("CityBenchmarkSeconds="), Seconds);
	FParse::Value(FCommandLine::Get(), TEXT("CityOutput="), Output);

	for (TActorIterator<ACityTestScene> It(GetWorld()); It; ++It)
	{
		Scene = *It;
	}
	Passes.SetNum(2);
	Passes[0].Name = TEXT("day");
	Passes[0].Hour = 13.f;
	Passes[1].Name = TEXT("night");
	Passes[1].Hour = 22.f;
}

void ACityCapture::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bFinished)
	{
		return;
	}
	if (!Scene)
	{
		UE_LOG(LogTemp, Error, TEXT("City capture: no scene to capture."));
		Finish(false);
		return;
	}
	if (ACityPlayerController* Controller = Cast<ACityPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->bCameraInputEnabled = false;
		Controller->bShowMouseCursor = false;
	}
	if (PhaseStart == 0.0)
	{
		PhaseStart = FPlatformTime::Seconds();
		LastFrame = PhaseStart;
		if (const UCityTierAsset* Tier = GetGameInstance()->GetSubsystem<UCityTierSubsystem>()->GetActiveTier())
		{
			HalfMap = Tier->MapSizeKm * 50000.0;
		}
		Scene->SetTimeOfDay(bScreenshots ? Hours[0] : Passes[0].Hour);
	}
	bScreenshots ? TickScreenshots() : TickBenchmark();
}

void ACityCapture::View(const FCityCameraState& State) const
{
	if (ACityCameraPawn* Pawn = Cast<ACityCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Pawn->SnapTo(State);
	}
}

void ACityCapture::TickBenchmark()
{
	const double Now = FPlatformTime::Seconds();
	const double FrameMs = (Now - LastFrame) * 1000.0;
	LastFrame = Now;
	FPass& Pass = Passes[Step];

	const double Elapsed = Now - PhaseStart;
	const double Path = bWarmingUp ? 0.0 : FMath::Clamp(Elapsed / Seconds, 0.0, 1.0);

	// One loop around the centre that goes from high up to street height and back.
	const double Angle = Path * 2.0 * UE_DOUBLE_PI;
	const double Height = 0.5 + 0.5 * FMath::Cos(Angle);
	View(MakeView(FMath::Cos(Angle) * HalfMap * 0.35, FMath::Sin(Angle) * HalfMap * 0.35,
		FMath::RadiansToDegrees(Angle) + 90.0, FMath::Lerp(14.0, 40.0, Height), FMath::Lerp(9000.0, 120000.0, Height)));

	if (bWarmingUp)
	{
		if (Elapsed >= WarmUpSeconds)
		{
			bWarmingUp = false;
			PhaseStart = Now;
		}
		return;
	}

	Pass.FrameMs.Add(static_cast<float>(FrameMs));
	Pass.GpuMs.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
	Pass.MaxDrawCalls = FMath::Max(Pass.MaxDrawCalls, GNumDrawCallsRHI[0]);
	if (Elapsed < Seconds)
	{
		return;
	}
	if (++Step < Passes.Num())
	{
		Scene->SetTimeOfDay(Passes[Step].Hour);
		bWarmingUp = true;
		PhaseStart = Now;
		return;
	}
	Finish(WriteBenchmark());
}

bool ACityCapture::Summarise(TArray<float> FrameMs, double& OutAverage, double& OutWorst1Percent)
{
	OutAverage = 0.0;
	OutWorst1Percent = 0.0;
	if (FrameMs.IsEmpty())
	{
		return false;
	}
	FrameMs.Sort(TGreater<float>());
	const int32 WorstCount = FMath::Max(1, FrameMs.Num() / 100);
	for (int32 Index = 0; Index < FrameMs.Num(); ++Index)
	{
		OutAverage += FrameMs[Index];
		OutWorst1Percent += Index < WorstCount ? FrameMs[Index] : 0.0;
	}
	OutAverage /= FrameMs.Num();
	OutWorst1Percent /= WorstCount;
	return true;
}

bool ACityCapture::WriteBenchmark() const
{
	const UCityTierAsset* Tier = GetGameInstance()->GetSubsystem<UCityTierSubsystem>()->GetActiveTier();
	if (!Tier)
	{
		UE_LOG(LogTemp, Error, TEXT("City benchmark: no active tier."));
		return false;
	}
	int32 Width = 0;
	int32 Height = 0;
	UGameplayStatics::GetPlayerController(this, 0)->GetViewportSize(Width, Height);
	FTextureMemoryStats Memory;
	RHIGetTextureMemoryStats(Memory);

	FString PassText;
	for (const FPass& Pass : Passes)
	{
		double Average = 0.0;
		double Worst = 0.0;
		double Gpu = 0.0;
		double GpuWorst = 0.0;
		if (!Summarise(Pass.FrameMs, Average, Worst))
		{
			return false;
		}
		Summarise(Pass.GpuMs, Gpu, GpuWorst);
		PassText += FString::Printf(TEXT("%s\n    \"%s\": { \"frames\": %d, \"averageMs\": %.2f, \"worst1PercentMs\": %.2f, \"averageFps\": %.1f, \"gpuAverageMs\": %.2f, \"maxDrawCalls\": %d }"),
			PassText.IsEmpty() ? TEXT("") : TEXT(","), Pass.Name, Pass.FrameMs.Num(), Average, Worst, 1000.0 / Average, Gpu, Pass.MaxDrawCalls);
	}
	const FString Json = FString::Printf(
		TEXT("{\n  \"scene\": \"stand-in\",\n  \"tier\": \"%s\",\n  \"targetFps\": %d,\n  \"rhi\": \"%s\",\n  \"resolution\": \"%dx%d\",\n  \"secondsPerPass\": %.0f,\n  \"textureMemoryMB\": %.0f,\n  \"passes\": {%s\n  }\n}\n"),
		*Tier->GetName(), Tier->TargetFps, GDynamicRHI ? GDynamicRHI->GetName() : TEXT("none"), Width, Height, Seconds,
		(Memory.StreamingMemorySize + Memory.NonStreamingMemorySize) / 1048576.0, *PassText);

	const FString Path = Output.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Benchmarks/latest.json") : Output;
	return FFileHelper::SaveStringToFile(Json, *Path);
}

void ACityCapture::TickScreenshots()
{
	const TArray<FCityCameraState> Views = StandardViews();
	const int32 ViewIndex = Step % Views.Num();
	const int32 HourIndex = Step / Views.Num();
	if (HourIndex >= UE_ARRAY_COUNT(Hours))
	{
		// Leave time for the last picture to be written.
		if (++FramesInStep > SettleFrames)
		{
			Finish(true);
		}
		return;
	}
	if (FramesInStep == 0)
	{
		Scene->SetTimeOfDay(Hours[HourIndex]);
	}
	View(Views[ViewIndex]);
	if (++FramesInStep == SettleFrames)
	{
		const FString Folder = Output.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Screenshots/Standard") : Output;
		FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("cam%d_%s.png"), ViewIndex + 1, HourNames[HourIndex]), false, false);
	}
	else if (FramesInStep > SettleFrames + 5)
	{
		FramesInStep = 0;
		++Step;
	}
}

void ACityCapture::Finish(bool bSuccess)
{
	bFinished = true;
	UE_LOG(LogTemp, Display, TEXT("City capture finished: %s"), bSuccess ? TEXT("success") : TEXT("failed"));
	FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 1);
}
