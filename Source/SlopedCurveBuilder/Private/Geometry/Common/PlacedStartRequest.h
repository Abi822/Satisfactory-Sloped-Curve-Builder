#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"

struct FPlacedStartRequest
{
	FVector StartPivot = FVector::ZeroVector;
	double YawDegrees = 0.0;
	int32 ExitSide = 0;
	int32 LaneCount = 1;
	FPieceSize PieceSize;

	FVector Direction() const;
	FTransform StartTransform() const;
	double StartTopHeight() const { return StartPivot.Z + 0.5 * PieceSize.ClampedThickness(); }

protected:
	bool IsStartWithinLimits() const;
	bool HasSameStartAs(const FPlacedStartRequest &Other) const;
	void SerializeStart(FArchive &Archive);
};
