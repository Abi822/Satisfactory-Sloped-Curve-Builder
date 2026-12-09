#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PlacedStartRequest.h"

struct FTurnRequest : FPlacedStartRequest
{
	bool bTurnsRight = true;
	int32 AheadCount = 1;
	int32 AsideCount = 1;

	double TurnSign() const { return bTurnsRight ? 1.0 : -1.0; }
	bool IsWithinLimits() const;

	bool operator==(const FTurnRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FTurnRequest& Request);
};
