#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CityTierSubsystem.generated.h"

class UCityTierAsset;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCityTierChanged, const UCityTierAsset&);

/** Owns the active tier asset and applies its console variables. */
UCLASS()
class CITYCORE_API UCityTierSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Switches tier while running. Returns false, and changes nothing, if the index or asset is not valid. */
	UFUNCTION(BlueprintCallable, Category = "City|Tier")
	bool SetActiveTierIndex(int32 Index);

	/** Null only when no tier asset could be loaded. */
	UFUNCTION(BlueprintPure, Category = "City|Tier")
	const UCityTierAsset* GetActiveTier() const { return ActiveTier; }

	FOnCityTierChanged OnTierChanged;

private:
	void ApplyDeviceProfile(const UCityTierAsset& Tier) const;
	void ApplyConsoleVariables(const UCityTierAsset& Tier) const;
	static void RemoveConsoleVariables();

	UPROPERTY(Transient)
	TObjectPtr<UCityTierAsset> ActiveTier;
};
