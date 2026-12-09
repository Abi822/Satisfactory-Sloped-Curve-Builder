#include "SmoothSlopeBuilderModule.h"

#include "Hooks/HologramHooks.h"

DEFINE_LOG_CATEGORY(LogSmoothSlopeBuilder);

void FSmoothSlopeBuilderModule::StartupModule()
{
#if !WITH_EDITOR
	FHologramHooks::Install();
#endif
}

IMPLEMENT_GAME_MODULE(FSmoothSlopeBuilderModule, SmoothSlopeBuilder);
