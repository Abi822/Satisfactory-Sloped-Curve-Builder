#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSmoothSlopeBuilder, Log, All);

class FSmoothSlopeBuilderModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
};
