#include "CityTierAsset.h"
#include "CityTierSettings.h"
#include "CityTierSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCityTierSwitchTest, "City.Core.TierSwitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCityTierSwitchTest::RunTest(const FString& Parameters)
{
	const UCityTierSettings* Settings = GetDefault<UCityTierSettings>();
	if (!TestEqual(TEXT("Four tiers are registered"), Settings->Tiers.Num(), 4))
	{
		return false;
	}

	// Values before any tier is applied, to check that they come back.
	TMap<FString, FString> Before;
	for (const TSoftObjectPtr<UCityTierAsset>& Soft : Settings->Tiers)
	{
		const UCityTierAsset* Tier = Soft.LoadSynchronous();
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *Soft.ToString()), Tier))
		{
			return false;
		}
		for (const TPair<FString, FString>& Entry : Tier->ConsoleVariables)
		{
			const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Entry.Key);
			if (TestNotNull(*FString::Printf(TEXT("%s exists"), *Entry.Key), Variable))
			{
				Before.Add(Entry.Key, Variable->GetString());
			}
		}
	}

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UCityTierSubsystem* Subsystem = GameInstance->GetSubsystem<UCityTierSubsystem>();
	if (TestNotNull(TEXT("Tier subsystem exists"), Subsystem))
	{
		int32 Notifications = 0;
		Subsystem->OnTierChanged.AddLambda([&Notifications](const UCityTierAsset&) { ++Notifications; });

		// Up and back down, so that values from a higher tier must not stay behind.
		const int32 Order[] = { 3, 2, 1, 0, 3, 0 };
		for (const int32 Index : Order)
		{
			TestTrue(TEXT("Switch succeeds"), Subsystem->SetActiveTierIndex(Index));
			const UCityTierAsset* Active = Subsystem->GetActiveTier();
			TestEqual(TEXT("Active asset"), Active, static_cast<const UCityTierAsset*>(Settings->Tiers[Index].Get()));
			for (const TPair<FString, FString>& Entry : Active->ConsoleVariables)
			{
				const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Entry.Key);
				TestEqual(FString::Printf(TEXT("%s on %s"), *Entry.Key, *Active->GetName()), Variable->GetFloat(), FCString::Atof(*Entry.Value));
			}
		}
		TestEqual(TEXT("One notification per switch"), Notifications, static_cast<int32>(UE_ARRAY_COUNT(Order)));

		AddExpectedError(TEXT("is not in the City Tiers project settings"), EAutomationExpectedErrorFlags::Contains, 1);
		const UCityTierAsset* Last = Subsystem->GetActiveTier();
		TestFalse(TEXT("A bad index is refused"), Subsystem->SetActiveTierIndex(99));
		TestEqual(TEXT("A bad index changes nothing"), Subsystem->GetActiveTier(), Last);
	}

	UWorld* World = GameInstance->GetWorld();
	GameInstance->Shutdown();
	if (World)
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	for (const TPair<FString, FString>& Entry : Before)
	{
		TestEqual(FString::Printf(TEXT("%s is restored"), *Entry.Key), IConsoleManager::Get().FindConsoleVariable(*Entry.Key)->GetString(), Entry.Value);
	}
	return true;
}

#endif
