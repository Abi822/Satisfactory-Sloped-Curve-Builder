#pragma once

#include "CoreMinimal.h"
#include "Geometry/FoundationDimensions.h"

struct FJCurveRequest
{
	FVector StartPivot = FVector::ZeroVector;
	double YawDegrees = 0.0;
	int32 ExitSide = 0;
	int32 ReachInFoundations = 1;
	int32 BendInFoundations = 1;
	double EndDrop = 0.0;
	int32 LaneCount = 1;
	FFoundationDimensions Foundation;

	FVector Direction() const;
	bool Climbs() const { return EndDrop < 0.0; }
	bool IsWithinLimits() const;

	bool operator==(const FJCurveRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FJCurveRequest& Request);
};
