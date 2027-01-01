#include "CityTierSubsystem.h"

#include "CityCoreModule.h"
#include "CityTierAsset.h"
#include "CityTierSettings.h"
#include "DeviceProfiles/DeviceProfile.h"
#include "DeviceProfiles/DeviceProfileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	const FName TierTag(TEXT("CityTier"));
}

void UCityTierSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	int32 Index = GetDefault<UCityTierSettings>()->DefaultTierIndex;
	int32 TierNumber = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("CityTier="), TierNumber))
	{
		Index = TierNumber - 1;
	}
	SetActiveTierIndex(Index);
}

void UCityTierSubsystem::Deinitialize()
{
	RemoveConsoleVariables();
	if (ActiveTier)
	{
		UDeviceProfileManager::Get().RestoreDefaultDeviceProfile();
	}
	ActiveTier = nullptr;
	Super::Deinitialize();
}

bool UCityTierSubsystem::SetActiveTierIndex(int32 Index)
{
	const UCityTierSettings* Settings = GetDefault<UCityTierSettings>();
	if (!Settings->Tiers.IsValidIndex(Index))
	{
		UE_LOG(LogCityCore, Error, TEXT("Tier index %d is not in the City Tiers project settings (%d entries)."), Index, Settings->Tiers.Num());
		return false;
	}

	UCityTierAsset* NewTier = Settings->Tiers[Index].LoadSynchronous();
	if (!NewTier)
	{
		UE_LOG(LogCityCore, Error, TEXT("Tier asset '%s' could not be loaded."), *Settings->Tiers[Index].ToString());
		return false;
	}

	RemoveConsoleVariables();
	ActiveTier = NewTier;
	ApplyDeviceProfile(*NewTier);
	ApplyConsoleVariables(*NewTier);
	UE_LOG(LogCityCore, Log, TEXT("Active tier: %s"), *NewTier->GetName());
	OnTierChanged.Broadcast(*NewTier);
	return true;
}

void UCityTierSubsystem::ApplyDeviceProfile(const UCityTierAsset& Tier) const
{
	UDeviceProfileManager& Manager = UDeviceProfileManager::Get();
	if (UDeviceProfile* Profile = Manager.FindProfile(Tier.DeviceProfile, false))
	{
		Manager.SetOverrideDeviceProfile(Profile);
	}
	else
	{
		UE_LOG(LogCityCore, Warning, TEXT("%s names unknown device profile '%s'."), *Tier.GetName(), *Tier.DeviceProfile);
	}
}

void UCityTierSubsystem::ApplyConsoleVariables(const UCityTierAsset& Tier) const
{
	for (const TPair<FString, FString>& Entry : Tier.ConsoleVariables)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Entry.Key))
		{
			Variable->Set(*Entry.Value, ECVF_SetByGameOverride, TierTag);
		}
		else
		{
			UE_LOG(LogCityCore, Warning, TEXT("%s sets unknown console variable '%s'."), *Tier.GetName(), *Entry.Key);
		}
	}
}

void UCityTierSubsystem::RemoveConsoleVariables()
{
	IConsoleManager::Get().UnsetAllConsoleVariablesWithTag(TierTag, ECVF_SetByGameOverride);
}
