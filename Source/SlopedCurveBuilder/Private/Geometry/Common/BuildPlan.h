#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildProblem.h"

struct FPlannedPiece
{
	FTransform Transform;
	bool bIsSecondOfPair = false;
};

struct FShapeSummary
{
	int32 TiltedCount = 0;
	int32 EaseInSteps = 0;
	int32 MiddleCount = 0;
	int32 EaseOutSteps = 0;
	double LargestStepDegrees = 0.0;
	double PeakTiltDegrees = 0.0;
	double HiddenSpare = 0.0;
	double ShortestScale = 1.0;
	double LongestScale = 1.0;

	void NoteScale(double Scale);
};

struct FBuildPlan
{
	EBuildProblem Problem = EBuildProblem::None;
	TArray<FPlannedPiece> Pieces;
	FShapeSummary Summary;

	static FBuildPlan Failed(EBuildProblem Problem);

	bool CanBuild() const { return Problem == EBuildProblem::None && Pieces.Num() > 0; }
	void AddLane(TConstArrayView<FTransform> Lane, const FVector &Offset = FVector::ZeroVector);
};
