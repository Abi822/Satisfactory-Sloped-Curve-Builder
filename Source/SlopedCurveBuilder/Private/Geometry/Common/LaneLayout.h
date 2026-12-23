#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"

struct FLaneLayout
{
	using FLaneOffsets = TArray<double, TInlineAllocator<4>>;

	static FLaneOffsets Offsets(int32 LaneCount, double LaneWidth);
	static int32 PlacedLaneIndex(int32 LaneCount);
	static TArray<FTransform> LevelRow(const FTransform &First, const FVector &Direction, double PieceLength, int32 PieceCount);
	static void SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneWidth, const FVector &Right, FBuildPlan &OutPlan);
	static void StackUp(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneHeight, FBuildPlan &OutPlan);
};
