#pragma once

#include "CoreMinimal.h"

class AFGBuildableWall;

struct FWallTypes
{
	static const AFGBuildableWall *StraightWallDefaults(UClass *BuildableClass);
	static double Thickness(const AFGBuildableWall &Defaults);
};
