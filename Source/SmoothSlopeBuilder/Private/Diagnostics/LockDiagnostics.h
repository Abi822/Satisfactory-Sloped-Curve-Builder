#pragma once

#include "CoreMinimal.h"

class AFGHologram;
class APlayerController;

struct FLockDiagnostics
{
	static void Install();
	static void Watch(const APlayerController& Controller, const AFGHologram& Hologram);
};
