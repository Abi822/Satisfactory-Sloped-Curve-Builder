#include "SmoothSlopeBuilderModule.h"

#include "Placement/FoundationHologramHooks.h"

DEFINE_LOG_CATEGORY(LogSmoothSlopeBuilder);

void FSmoothSlopeBuilderModule::StartupModule()
{
#if !WITH_EDITOR
	FFoundationHologramHooks::Install();
#endif
}

IMPLEMENT_GAME_MODULE(FSmoothSlopeBuilderModule, SmoothSlopeBuilder);
