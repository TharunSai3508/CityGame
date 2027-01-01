#include "CityZonesModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCityZones);

class FCityZonesModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCityZones, Log, TEXT("CityZones loaded")); }
};

IMPLEMENT_MODULE(FCityZonesModule, CityZones)
