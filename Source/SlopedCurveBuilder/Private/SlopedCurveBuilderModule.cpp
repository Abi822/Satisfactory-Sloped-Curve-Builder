#include "SlopedCurveBuilderModule.h"
#include "Hooks/HologramHooks.h"

DEFINE_LOG_CATEGORY(LogSlopedCurveBuilder);

void FSlopedCurveBuilderModule::StartupModule()
{
#if !WITH_EDITOR
	FHologramHooks::Install();
#endif
}

IMPLEMENT_GAME_MODULE(FSlopedCurveBuilderModule, SlopedCurveBuilder);
