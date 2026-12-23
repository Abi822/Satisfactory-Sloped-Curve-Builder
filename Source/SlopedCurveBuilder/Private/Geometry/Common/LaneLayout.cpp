#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/BuildLimits.h"

namespace
{
	int32 ClampedLaneCount(int32 LaneCount)
	{
		return FMath::Clamp(LaneCount, 1, FBuildLimits::MaxLaneCount);
	}
}

FLaneLayout::FLaneOffsets FLaneLayout::Offsets(int32 LaneCount, double LaneWidth)
{
	const int32 Count = ClampedLaneCount(LaneCount);
	const int32 PlacedLane = PlacedLaneIndex(Count);
	FLaneOffsets LaneOffsets;
	for (int32 Lane = 0; Lane < Count; ++Lane)
	{
		LaneOffsets.Add((Lane - PlacedLane) * LaneWidth);
	}
	return LaneOffsets;
}

int32 FLaneLayout::PlacedLaneIndex(int32 LaneCount)
{
	return (ClampedLaneCount(LaneCount) - 1) / 2;
}

TArray<FTransform> FLaneLayout::LevelRow(const FTransform &First, const FVector &Direction, double PieceLength, int32 PieceCount)
{
	TArray<FTransform> Row;
	Row.Reserve(PieceCount);
	for (int32 Index = 0; Index < PieceCount; ++Index)
	{
		Row.Add(FTransform(First.GetRotation(), First.GetLocation() + Direction * (Index * PieceLength)));
	}
	return Row;
}

void FLaneLayout::SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneWidth, const FVector &Right, FBuildPlan &OutPlan)
{
	for (const double LaneOffset : Offsets(LaneCount, LaneWidth))
	{
		OutPlan.AddLane(PlacedLane, Right * LaneOffset);
	}
}

void FLaneLayout::StackUp(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneHeight, FBuildPlan &OutPlan)
{
	for (int32 Lane = 0; Lane < ClampedLaneCount(LaneCount); ++Lane)
	{
		OutPlan.AddLane(PlacedLane, FVector::UpVector * (Lane * LaneHeight));
	}
}
