#include "Geometry/SlopeLanes.h"

#include "Geometry/SlopeLimits.h"

namespace
{
	int32 ClampedLaneCount(int32 LaneCount)
	{
		return FMath::Clamp(LaneCount, 1, FSlopeLimits::MaxLaneCount);
	}
}

FSlopeLanes::FLaneOffsets FSlopeLanes::Offsets(int32 LaneCount, double LaneWidth)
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

FSlopeLanes::FLaneOffsets FSlopeLanes::StackedOffsets(int32 LaneCount, double LaneHeight)
{
	FLaneOffsets LaneOffsets;
	for (int32 Lane = 0; Lane < ClampedLaneCount(LaneCount); ++Lane)
	{
		LaneOffsets.Add(Lane * LaneHeight);
	}
	return LaneOffsets;
}

int32 FSlopeLanes::PlacedLaneIndex(int32 LaneCount)
{
	return (ClampedLaneCount(LaneCount) - 1) / 2;
}

void FSlopeLanes::SpreadAcross(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneWidth, const FVector& Right, TArray<FPlannedFoundation>& OutFoundations)
{
	CopyAcross(PlacedLane, Offsets(LaneCount, LaneWidth), PlacedLaneIndex(LaneCount), Right, OutFoundations);
}

void FSlopeLanes::StackUp(TConstArrayView<FTransform> PlacedLane, int32 LaneCount, double LaneHeight, TArray<FPlannedFoundation>& OutFoundations)
{
	CopyAcross(PlacedLane, StackedOffsets(LaneCount, LaneHeight), 0, FVector::UpVector, OutFoundations);
}

void FSlopeLanes::CopyAcross(TConstArrayView<FTransform> PlacedLane, TConstArrayView<double> LaneOffsets, int32 PlacedLaneNumber, const FVector& Across, TArray<FPlannedFoundation>& OutFoundations)
{
	OutFoundations.Reserve(OutFoundations.Num() + PlacedLane.Num() * LaneOffsets.Num());
	for (int32 Lane = 0; Lane < LaneOffsets.Num(); ++Lane)
	{
		for (int32 Index = 0; Index < PlacedLane.Num(); ++Index)
		{
			FTransform Transform = PlacedLane[Index];
			Transform.AddToTranslation(Across * LaneOffsets[Lane]);
			OutFoundations.Add(FPlannedFoundation{Transform, Lane == PlacedLaneNumber && Index == 0, Index % 2 == 1});
		}
	}
}
