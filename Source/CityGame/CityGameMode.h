#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CityGameMode.generated.h"

/** Starts the stand-in city, and the benchmark or screenshots when asked for on the command line. */
UCLASS()
class CITYGAME_API ACityGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACityGameMode();
	virtual void StartPlay() override;
};
