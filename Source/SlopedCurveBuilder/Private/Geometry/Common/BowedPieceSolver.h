#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideShape.h"
#include "Geometry/Common/SideView.h"

class FBowedPieceSolver
{
public:
	FBowedPieceSolver(const FSideViewGap &InGap, double InMiddleDrop) : Gap(InGap), MiddleDrop(InMiddleDrop) {}

	TOptional<FSideShape> FindSmoothestShape(int32 FewestPieces) const;
	static TOptional<double> EvenlyTurningMiddleDrop(const FSideViewGap &Gap);

private:
	TArray<double> TiltsOf(int32 PieceCount, double Rise, double Sag) const;
	TOptional<double> SagReachingEnd(int32 PieceCount, double Rise) const;
	TOptional<FSideShape> ShapeWithRise(int32 PieceCount, double Rise) const;
	TOptional<FSideShape> ShapeThroughMiddle(int32 PieceCount) const;
	TOptional<FSideShape> ShapeWithEnoughPieces(int32 PieceCount) const;
	TOptional<FSideShape> ShapeWithSmoothCount(int32 PieceCount) const;
	int32 StartingPieceCount(double PathLength, int32 FewestPieces) const;
	int32 SmoothPieceCount(const FSideShape &Shape) const;

	FSideViewGap Gap;
	double MiddleDrop = 0.0;
};
