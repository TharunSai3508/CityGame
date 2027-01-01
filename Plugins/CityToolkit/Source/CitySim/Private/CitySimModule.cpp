#include "CitySimModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCitySim);

class FCitySimModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCitySim, Log, TEXT("CitySim loaded")); }
};

IMPLEMENT_MODULE(FCitySimModule, CitySim)
