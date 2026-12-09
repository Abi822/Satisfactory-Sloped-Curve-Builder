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

FLaneLayout::FLaneOffsets FLaneLayout::StackedOffsets(int32 LaneCount, double LaneHeight)
{
	FLaneOffsets LaneOffsets;
	for (int32 Lane = 0; Lane < ClampedLaneCount(LaneCount); ++Lane)
	{
		LaneOffsets.Add(Lane * LaneHeight);
	}
	return LaneOffsets;
}

int32 FLaneLayout::PlacedLaneIndex(int32 LaneCount)
{
	return (ClampedLaneCount(LaneCount) - 1) / 2;
}

void FLaneLayout::SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneWidth, const FVector& Right, TArray<FPlannedPiece>& OutPieces)
{
	CopyAcross(PlacedLane, Offsets(LaneCount, LaneWidth), PlacedLaneIndex(LaneCount), Right, OutPieces);
}

void FLaneLayout::StackUp(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneHeight, TArray<FPlannedPiece>& OutPieces)
{
	CopyAcross(PlacedLane, StackedOffsets(LaneCount, LaneHeight), 0, FVector::UpVector, OutPieces);
}

void FLaneLayout::CopyAcross(TConstArrayView<FTransform> PlacedLane, TConstArrayView<double> LaneOffsets, int32 PlacedLaneNumber, const FVector& Across, TArray<FPlannedPiece>& OutPieces)
{
	OutPieces.Reserve(OutPieces.Num() + PlacedLane.Num() * LaneOffsets.Num());
	for (int32 Lane = 0; Lane < LaneOffsets.Num(); ++Lane)
	{
		for (int32 Index = 0; Index < PlacedLane.Num(); ++Index)
		{
			FTransform Transform = PlacedLane[Index];
			Transform.AddToTranslation(Across * LaneOffsets[Lane]);
			OutPieces.Add(FPlannedPiece{Transform, Lane == PlacedLaneNumber && Index == 0, Index % 2 == 1});
		}
	}
}
