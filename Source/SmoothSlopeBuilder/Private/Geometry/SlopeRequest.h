#pragma once

#include "CoreMinimal.h"
#include "Geometry/PieceSize.h"
#include "Geometry/SlopeLimits.h"

struct FSlopeRequest
{
	FVector StartPivot = FVector::ZeroVector;
	double YawDegrees = 0.0;
	int32 ExitSide = 0;
	int32 LengthInFoundations = 1;
	double EndDrop = 0.0;
	int32 LaneCount = 1;
	bool bEndsOnRamp = false;
	double RampEdgeDistance = 0.0;
	double RampTiltDegrees = 0.0;
	double MaxTiltDegrees = FSlopeLimits::DefaultPeakTiltDegrees;
	FPieceSize PieceSize;

	FVector Direction() const;
	bool IsWithinLimits() const;

	bool operator==(const FSlopeRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FSlopeRequest& Request);
};
