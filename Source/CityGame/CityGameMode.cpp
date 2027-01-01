#include "CityGameMode.h"

#include "CityCameraPawn.h"
#include "CityCapture.h"
#include "CityHud.h"
#include "CityPlayerController.h"
#include "CityTestScene.h"
#include "Engine/World.h"

ACityGameMode::ACityGameMode()
{
	DefaultPawnClass = ACityCameraPawn::StaticClass();
	PlayerControllerClass = ACityPlayerController::StaticClass();
	HUDClass = ACityHud::StaticClass();
}

void ACityGameMode::StartPlay()
{
	GetWorld()->SpawnActor<ACityTestScene>();
	if (ACityCapture::IsRequested())
	{
		GetWorld()->SpawnActor<ACityCapture>();
	}
	Super::StartPlay();
}
