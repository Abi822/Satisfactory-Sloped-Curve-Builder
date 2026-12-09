#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSlopedCurveBuilder, Log, All);

class FSlopedCurveBuilderModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
};
