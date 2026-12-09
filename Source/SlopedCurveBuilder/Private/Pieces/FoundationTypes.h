#pragma once

#include "CoreMinimal.h"

struct FFoundationTypes
{
	static bool IsFoundation(const UClass *BuildableClass);
	static bool IsRamp(const UClass *BuildableClass);
};
