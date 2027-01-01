#include "CityRoadsModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCityRoads);

class FCityRoadsModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCityRoads, Log, TEXT("CityRoads loaded")); }
};

IMPLEMENT_MODULE(FCityRoadsModule, CityRoads)
