#include "CityCoreModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCityCore);

class FCityCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCityCore, Log, TEXT("CityCore loaded")); }
};

IMPLEMENT_MODULE(FCityCoreModule, CityCore)
