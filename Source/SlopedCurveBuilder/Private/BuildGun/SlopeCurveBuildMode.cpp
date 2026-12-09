#include "BuildGun/SlopeCurveBuildMode.h"
#include "Hologram/FGHologram.h"

USlopeCurveBuildMode::USlopeCurveBuildMode()
{
	mDisplayName = NSLOCTEXT("SlopedCurveBuilder", "BuildMode.SlopeCurve", "Slope Curve");
}

bool USlopeCurveBuildMode::IsActiveOn(const AFGHologram& Hologram)
{
	return Hologram.IsCurrentBuildMode(StaticClass());
}
