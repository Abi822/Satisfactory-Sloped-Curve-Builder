#pragma once

#include "CoreMinimal.h"
#include "Sessions/BuildModeSession.h"

class AFGBuildableHologram;
class AFGHologram;

class FSessionRegistry
{
public:
	static FBuildModeSession *Find(const AFGHologram *Hologram);
	static FBuildModeSession *FindPlayerSession(const AFGHologram *Hologram);
	static FBuildModeSession *SyncPlayerSession(AFGHologram *Hologram);
	static void AdoptReceived(AFGHologram &Hologram, TUniquePtr<FBuildModeSession> Session);
	static TUniquePtr<FBuildModeSession> CreateSession(EBuildShape Shape, AFGBuildableHologram &Hologram, const FSessionCarryOver &CarryOver);

private:
	struct FRegistryState
	{
		TMap<const AFGHologram *, TUniquePtr<FBuildModeSession>> Sessions;
		uint64 LastCleanupFrame = 0;
	};

	static FRegistryState &State();
	static FBuildModeSession *OnlyPlayerSession(FBuildModeSession *Session);
	static FBuildModeSession *SyncWithBuildMode(AFGHologram &Hologram);
	static void ForgetDestroyedHolograms();
	static void EndAndForget(const AFGHologram &Hologram);
};
