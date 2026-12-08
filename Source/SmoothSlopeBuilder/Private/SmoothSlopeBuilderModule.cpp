#include "SmoothSlopeBuilderModule.h"

#include "Diagnostics/LockDiagnostics.h"
#include "Placement/HologramHooks.h"

DEFINE_LOG_CATEGORY(LogSmoothSlopeBuilder);

void FSmoothSlopeBuilderModule::StartupModule()
{
#if !WITH_EDITOR
	FHologramHooks::Install();
	FLockDiagnostics::Install();
#endif
}

IMPLEMENT_GAME_MODULE(FSmoothSlopeBuilderModule, SmoothSlopeBuilder);
