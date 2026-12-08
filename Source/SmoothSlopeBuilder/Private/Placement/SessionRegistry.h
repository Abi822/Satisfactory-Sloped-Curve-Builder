#pragma once

#include "CoreMinimal.h"
#include "Placement/BuildModeSession.h"

class AFGBuildableHologram;
class AFGHologram;
class USlopeBuilderBuildMode;

class FSessionRegistry
{
public:
	static FBuildModeSession* Find(const AFGHologram* Hologram);
	static FBuildModeSession* FindPlayerSession(const AFGHologram* Hologram);
	static FBuildModeSession* SyncPlayerSession(AFGHologram* Hologram);
	static void AdoptReceived(AFGHologram& Hologram, TUniquePtr<FBuildModeSession> Session);
	static TUniquePtr<FBuildModeSession> CreateSession(EBuildKind Kind, AFGBuildableHologram& Hologram, const USlopeBuilderBuildMode* BuildMode, int32 EndHeightSteps);

private:
	struct FRegistryState
	{
		TMap<const AFGHologram*, TUniquePtr<FBuildModeSession>> Sessions;
		uint64 LastCleanupFrame = 0;
	};

	static FRegistryState& State();
	static FBuildModeSession* SyncWithBuildMode(AFGHologram& Hologram);
	static void ForgetDestroyedHolograms();
	static void EndAndForget(const AFGHologram& Hologram);
};
