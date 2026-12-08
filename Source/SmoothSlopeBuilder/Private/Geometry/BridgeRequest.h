#pragma once

#include "CoreMinimal.h"
#include "Geometry/FoundationDimensions.h"

struct FBridgeEnd
{
	FVector TopEdge = FVector::ZeroVector;
	double TiltDegrees = 0.0;
	double FaceLeanDegrees = 0.0;

	bool IsWithinLimits() const;
	bool IsLevel() const;

	bool operator==(const FBridgeEnd& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FBridgeEnd& End);
};

struct FBridgeRequest
{
	double YawDegrees = 0.0;
	FBridgeEnd Start;
	FBridgeEnd End;
	bool bBendsSideways = false;
	int32 EndQuarterTurns = 0;
	FFoundationDimensions Foundation;

	FVector Direction() const;
	bool IsWithinLimits() const;

	bool operator==(const FBridgeRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FBridgeRequest& Request);
};
