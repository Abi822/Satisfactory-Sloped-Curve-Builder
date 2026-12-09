#pragma once

#include "CoreMinimal.h"

class AFGHologram;
class APlayerController;
class FBuildModeSession;

struct FLocalBuilder
{
	static FBuildModeSession *SyncSession(AFGHologram *Hologram);
	static APlayerController *ControllerOf(const AFGHologram &Hologram);
};
