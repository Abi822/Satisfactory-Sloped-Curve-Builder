#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/PlacedStartRequest.h"

struct FSlopeRequest : FPlacedStartRequest
{
	int32 LengthInPieces = 1;
	double EndDrop = 0.0;
	bool bEndsOnRamp = false;
	double RampEdgeDistance = 0.0;
	double RampTiltDegrees = 0.0;
	double MaxTiltDegrees = FBuildLimits::DefaultPeakTiltDegrees;

	bool Climbs() const { return EndDrop < 0.0; }
	bool IsLevelRow() const;
	double EndEdgeDistance() const;
	bool IsWithinLimits() const;

	bool operator==(const FSlopeRequest &Other) const;
	friend FArchive &operator<<(FArchive &Archive, FSlopeRequest &Request);
};
