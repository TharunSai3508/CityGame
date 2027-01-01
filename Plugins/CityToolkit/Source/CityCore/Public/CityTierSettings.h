#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CityTierSettings.generated.h"

class UCityTierAsset;

/** Project settings: the tier assets in order, and the one used at start. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "City Tiers"))
class CITYCORE_API UCityTierSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Tiers")
	TArray<TSoftObjectPtr<UCityTierAsset>> Tiers;

	/** Index into Tiers. -CityTier=N on the command line (1 to 4) overrides it. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiers", meta = (ClampMin = "0"))
	int32 DefaultTierIndex = 0;
};
