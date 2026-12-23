#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideShape.h"
#include "Geometry/Common/SideView.h"

struct FStretchedShape : FTiltShape
{
	double StretchedLength = 0.0;
	bool bEndsTuckUnder = false;

	bool IsBetterThan(const FStretchedShape &Other) const
	{
		return bEndsTuckUnder != Other.bEndsTuckUnder ? bEndsTuckUnder : LargestStep < Other.LargestStep;
	}
};

class FStretchedPieceSolver
{
public:
	explicit FStretchedPieceSolver(const FSideViewGap &InGap) : Gap(InGap) {}

	TOptional<FSideShape> FindLandingShape() const;

private:
	TOptional<FStretchedShape> FindGentlestShape() const;
	TOptional<FStretchedShape> GentlestShapeOf(int32 PieceCount) const;
	bool EndsTuckUnder(double FirstTilt, double LastTilt) const;
	FVector2D ReachPerLength(const FTiltShape &Shape) const;
	TOptional<FStretchedShape> SolvePeakTilt(int32 PieceCount, int32 MiddleCount, int32 EaseInSteps) const;

	FSideViewGap Gap;
};
