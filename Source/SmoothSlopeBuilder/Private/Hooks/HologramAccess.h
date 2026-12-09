#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGBuildableHologram.h"

struct FHologramAccess : AFGBuildableHologram
{
	static bool IsSnapKeyHeld(const AFGHologram& Hologram)
	{
		return Hologram.*(&FHologramAccess::mSnapToGuideLines);
	}
};
