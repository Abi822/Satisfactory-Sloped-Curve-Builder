#include "Geometry/SlopeLanes.h"

#include "Geometry/SlopeLimits.h"

namespace
{
	int32 ClampedLaneCount(int32 LaneCount)
	{
		return FMath::Clamp(LaneCount, 1, FSlopeLimits::MaxLaneCount);
	}
}

FSlopeLanes::FLaneOffsets FSlopeLanes::Offsets(int32 LaneCount, double FoundationSize)
{
	const int32 Count = ClampedLaneCount(LaneCount);
	const int32 PlacedLane = PlacedLaneIndex(Count);
	FLaneOffsets LaneOffsets;
	for (int32 Lane = 0; Lane < Count; ++Lane)
	{
		LaneOffsets.Add((Lane - PlacedLane) * FoundationSize);
	}
	return LaneOffsets;
}

int32 FSlopeLanes::PlacedLaneIndex(int32 LaneCount)
{
	return (ClampedLaneCount(LaneCount) - 1) / 2;
}
