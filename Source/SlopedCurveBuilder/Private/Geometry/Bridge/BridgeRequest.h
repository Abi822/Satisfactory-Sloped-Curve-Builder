#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"

struct FBridgeEnd
{
	FVector TopEdge = FVector::ZeroVector;
	double TiltDegrees = 0.0;
	double FaceLeanDegrees = 0.0;

	bool IsWithinLimits() const;
	bool IsLevel() const;

	bool operator==(const FBridgeEnd &Other) const;
	friend FArchive &operator<<(FArchive &Archive, FBridgeEnd &End);
};

struct FBridgeRequest
{
	double YawDegrees = 0.0;
	FBridgeEnd Start;
	FBridgeEnd End;
	bool bBendsSideways = false;
	bool bArches = false;
	int32 EndQuarterTurns = 0;
	int32 LaneCount = 1;
	bool bCanLeaveVertically = false;
	double UprightInset = 0.0;
	int32 MiddleLiftSteps = 0;
	FPieceSize PieceSize;

	FVector Direction() const;
	FVector EntryDirection() const;
	bool IsWithinLimits() const;

	bool operator==(const FBridgeRequest &Other) const;
	friend FArchive &operator<<(FArchive &Archive, FBridgeRequest &Request);
};
