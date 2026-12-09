#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideProfile.h"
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

	TOptional<FStretchedShape> FindGentlestShape() const;
	FSideProfile ProfileOf(const FStretchedShape &Shape) const;
	FSideShape SideShapeOf(const FStretchedShape &Shape) const;

private:
	FVector2D ReachPerLength(const FTiltShape &Shape) const;
	TOptional<FStretchedShape> SolvePeakTilt(int32 PieceCount, int32 MiddleCount, int32 EaseInSteps) const;

	FSideViewGap Gap;
};
