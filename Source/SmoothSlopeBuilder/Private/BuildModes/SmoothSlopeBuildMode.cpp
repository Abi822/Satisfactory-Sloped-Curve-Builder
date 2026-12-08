#include "BuildModes/SmoothSlopeBuildMode.h"

#include "Hologram/FGHologram.h"

USmoothSlopeBuildMode::USmoothSlopeBuildMode()
{
	mDisplayName = NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope", "Smooth Slope");
}

bool USmoothSlopeBuildMode::IsActiveOn(const AFGHologram& Hologram)
{
	return Hologram.IsCurrentBuildMode(StaticClass());
}
