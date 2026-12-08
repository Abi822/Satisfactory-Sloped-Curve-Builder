#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopePlan.h"

struct FSlopeLanes
{
	using FLaneOffsets = TArray<double, TInlineAllocator<4>>;

	static FLaneOffsets Offsets(int32 LaneCount, double LaneWidth);
	static FLaneOffsets StackedOffsets(int32 LaneCount, double LaneHeight);
	static int32 PlacedLaneIndex(int32 LaneCount);
	static void SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneWidth, const FVector& Right, TArray<FPlannedFoundation>& OutFoundations);
	static void StackUp(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneHeight, TArray<FPlannedFoundation>& OutFoundations);

private:
	static void CopyAcross(TConstArrayView<FTransform> PlacedLane, TConstArrayView<double> LaneOffsets, int32 PlacedLaneNumber, const FVector& Across, TArray<FPlannedFoundation>& OutFoundations);
};
