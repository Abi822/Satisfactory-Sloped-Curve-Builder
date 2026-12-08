#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopePlan.h"

struct FSlopeLanes
{
	using FLaneOffsets = TArray<double, TInlineAllocator<4>>;

	static FLaneOffsets Offsets(int32 LaneCount, double FoundationSize);
	static int32 PlacedLaneIndex(int32 LaneCount);
	static void SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double FoundationSize, const FVector& Right, TArray<FPlannedFoundation>& OutFoundations);
};
