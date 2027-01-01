#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CityHud.generated.h"

/** Stand-in overlay: the camera controls, and a message while the window does not receive keys. Stage 2 replaces it with real UI. */
UCLASS()
class CITYGAME_API ACityHud : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
