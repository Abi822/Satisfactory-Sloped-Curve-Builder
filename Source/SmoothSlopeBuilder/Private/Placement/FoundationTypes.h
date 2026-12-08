#pragma once

#include "CoreMinimal.h"
#include "Geometry/FoundationDimensions.h"

class AFGBuildableFoundation;
class AFGHologram;

struct FFoundationTypes
{
	static const AFGBuildableFoundation* SquareFoundationDefaults(const UClass* BuildableClass);
	static bool IsFoundation(const UClass* BuildableClass);
	static bool IsRamp(const UClass* BuildableClass);
	static bool IsEligibleHologram(const AFGHologram* Hologram);
	static FFoundationDimensions DimensionsBuiltBy(const AFGHologram& Hologram);
};
