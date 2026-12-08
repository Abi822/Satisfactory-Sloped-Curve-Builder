#include "Diagnostics/LockDiagnostics.h"

#include "Equipment/FGBuildGunBuild.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "Patching/NativeHookManager.h"
#include "SmoothSlopeBuilderModule.h"

namespace LockDiagnosticsState
{
	bool bWasLockKeyDown = false;
	bool bWasLocked = false;
	uint64 LastWatchedFrame = 0;
}

void FLockDiagnostics::Install()
{
	SUBSCRIBE_METHOD(AFGHologram::LockHologramPosition,
		[](auto& Scope, AFGHologram* Self, bool bLock)
		{
			UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Lock diagnostics: frame %llu LockHologramPosition(%s) on %s, locked before %d, can lock %d"),
				GFrameCounter, bLock ? TEXT("true") : TEXT("false"), *GetNameSafe(Self),
				Self ? int32(Self->IsHologramLocked()) : -1, Self ? int32(Self->CanLockHologram()) : -1);
			if (!bLock)
			{
				FDebug::DumpStackTraceToLog(TEXT("Lock diagnostics: unlock called from"), ELogVerbosity::Log);
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(UFGBuildGunStateBuild::Server_ToggleHologramPositionLock_Implementation, GetMutableDefault<UFGBuildGunStateBuild>(),
		[](auto& Scope, UFGBuildGunStateBuild* Self)
		{
			UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Lock diagnostics: frame %llu build gun lock toggle for %s"),
				GFrameCounter, *GetNameSafe(Self ? Self->GetHologram() : nullptr));
		});
}

void FLockDiagnostics::Watch(const APlayerController& Controller, const AFGHologram& Hologram)
{
	using namespace LockDiagnosticsState;
	if (LastWatchedFrame == GFrameCounter)
	{
		return;
	}
	LastWatchedFrame = GFrameCounter;
	const bool bLockKeyDown = Controller.IsInputKeyDown(EKeys::H);
	const bool bLocked = Hologram.IsHologramLocked();
	if (bLockKeyDown && !bWasLockKeyDown)
	{
		UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Lock diagnostics: frame %llu H pressed, %s locked %d at %s"),
			GFrameCounter, *GetNameSafe(&Hologram), int32(bLocked), *Hologram.GetActorLocation().ToString());
	}
	if (bLocked != bWasLocked)
	{
		UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Lock diagnostics: frame %llu %s is now %s"),
			GFrameCounter, *GetNameSafe(&Hologram), bLocked ? TEXT("locked") : TEXT("unlocked"));
	}
	bWasLockKeyDown = bLockKeyDown;
	bWasLocked = bLocked;
}
