#include "CityToolkitEditorModule.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogCityToolkitEditor);

class FCityToolkitEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { UE_LOG(LogCityToolkitEditor, Log, TEXT("CityToolkitEditor loaded")); }
};

IMPLEMENT_MODULE(FCityToolkitEditorModule, CityToolkitEditor)
