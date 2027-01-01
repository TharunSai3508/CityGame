#include "CityWorldModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCityWorld);

class FCityWorldModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCityWorld, Log, TEXT("CityWorld loaded")); }
};

IMPLEMENT_MODULE(FCityWorldModule, CityWorld)
