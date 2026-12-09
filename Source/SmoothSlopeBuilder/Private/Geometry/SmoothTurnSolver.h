#pragma once

#include "CoreMinimal.h"

struct FTurnGap
{
	double OuterReach = 0.0;
	double OuterEdge = 0.0;
	double FoundationLength = 800.0;
	double FoundationWidth = 800.0;
	TArray<double, TInlineAllocator<4>> LaneDepths;
};

struct FTurnPiece
{
	FVector2D Centre = FVector2D::ZeroVector;
	double Heading = 0.0;
	double Length = 0.0;
};

struct FTurnShape
{
	TArray<double> JointTurns;
	TArray<double> Headings;
	TArray<FVector2D> OuterCorners;
	double WorstStretch = 0.0;

	int32 PieceCount() const { return Headings.Num(); }
	double LargestJointTurn() const;
	double HeadingBeforeJoint(int32 Joint) const;
	double HeadingAfterJoint(int32 Joint) const;
};

class FSmoothTurnSolver
{
public:
	explicit FSmoothTurnSolver(const FTurnGap& InGap) : Gap(InGap) {}

	TOptional<FTurnShape> FindLeastStretchedShape() const;
	TArray<FTurnPiece> LayLane(const FTurnShape& Shape, double Depth) const;

private:
	FTurnShape ShapeWith(int32 PieceCount) const;
	TOptional<double> WorstStretchOf(const FTurnShape& Shape) const;
	bool StaysOnStartFoundation(const FTurnPiece& FirstPiece) const;

	FTurnGap Gap;
};
