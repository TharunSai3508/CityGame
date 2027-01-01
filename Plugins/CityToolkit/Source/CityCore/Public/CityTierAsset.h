#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CityTierAsset.generated.h"

/** One quality tier. Game code reads values from the active asset and never asks which tier is active. */
UCLASS(BlueprintType)
class CITYCORE_API UCityTierAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tier")
	FText DisplayName;

	/** Width of the playable map. Saves keep their own size. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World", meta = (ClampMin = "1", Units = "km"))
	float MapSizeKm = 2.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0"))
	int32 MaxVisibleVehicles = 600;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0"))
	int32 MaxVisiblePedestrians = 200;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0"))
	int32 MaxSimulatedCitizens = 20000;

	/** Real lights kept near the camera at night. The baked city light map covers the rest. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rendering", meta = (ClampMin = "0"))
	int32 MaxNightLights = 20;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rendering", meta = (ClampMin = "15"))
	int32 TargetFps = 30;

	/** Device profile to use, for texture size limits. See Config/DefaultDeviceProfiles.ini. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rendering")
	FString DeviceProfile;

	/** Console variables set while this tier is active, and removed when it is not. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rendering")
	TMap<FString, FString> ConsoleVariables;
};
