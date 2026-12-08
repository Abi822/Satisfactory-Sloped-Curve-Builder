#pragma once

#include "CoreMinimal.h"

class AFGHologram;
class FBuildModeSession;

struct FLocalBuilder
{
	static FBuildModeSession* SyncSession(AFGHologram* Hologram);
};
