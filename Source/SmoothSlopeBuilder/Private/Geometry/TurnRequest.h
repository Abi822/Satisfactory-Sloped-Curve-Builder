#pragma once

#include "CoreMinimal.h"
#include "Geometry/FoundationDimensions.h"

struct FTurnRequest
{
	FVector StartPivot = FVector::ZeroVector;
	double YawDegrees = 0.0;
	int32 ExitSide = 0;
	bool bTurnsRight = true;
	int32 AheadCount = 1;
	int32 AsideCount = 1;
	int32 LaneCount = 1;
	FFoundationDimensions Foundation;

	FVector Direction() const;
	double TurnSign() const { return bTurnsRight ? 1.0 : -1.0; }
	int32 TurnSize() const { return FMath::Min(AheadCount, AsideCount); }
	bool IsWithinLimits() const;

	bool operator==(const FTurnRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FTurnRequest& Request);
};
