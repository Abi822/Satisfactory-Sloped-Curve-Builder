#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGBuildableHologram.h"
#include "Hologram/FGWallHologram.h"

struct FHologramAccess : AFGBuildableHologram
{
	static bool IsSnapKeyHeld(const AFGHologram &Hologram)
	{
		return Hologram.*(&FHologramAccess::mSnapToGuideLines);
	}

	static double GridSnapSize(const AFGBuildableHologram &Hologram)
	{
		return Hologram.*(&FHologramAccess::mGridSnapSize);
	}
};

struct FWallHologramAccess : AFGWallHologram
{
	static void ForgetUpgradeTarget(AFGWallHologram &Hologram)
	{
		Hologram.*(&FWallHologramAccess::mUpgradeTarget) = nullptr;
	}
};
