#pragma once

#include "CoreMinimal.h"
#include "Geometry/SideProfile.h"
#include "Geometry/SideView.h"

struct FBridgeShape : FTiltShape
{
	double PieceLength = 0.0;
	bool bEndsTuckUnder = false;

	bool IsBetterThan(const FBridgeShape& Other) const
	{
		return bEndsTuckUnder != Other.bEndsTuckUnder ? bEndsTuckUnder : LargestStep < Other.LargestStep;
	}
};

class FSmoothBridgeSolver
{
public:
	explicit FSmoothBridgeSolver(const FSideViewGap& InGap) : Gap(InGap) {}

	TOptional<FBridgeShape> FindGentlestShape() const;
	FSideProfile ProfileOf(const FBridgeShape& Shape) const;

private:
	FVector2D ReachPerLength(const FTiltShape& Shape) const;
	TOptional<FBridgeShape> SolvePeakTilt(int32 PieceCount, int32 MiddleCount, int32 EaseInSteps) const;

	FSideViewGap Gap;
};
