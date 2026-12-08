#pragma once

#include "CoreMinimal.h"

struct FSlopeLanes
{
	using FLaneOffsets = TArray<double, TInlineAllocator<4>>;

	static FLaneOffsets Offsets(int32 LaneCount, double FoundationSize);
	static int32 PlacedLaneIndex(int32 LaneCount);
};
