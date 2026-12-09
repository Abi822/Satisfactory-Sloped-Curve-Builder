#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildProblem.h"

struct FPlannedPiece
{
	FTransform Transform;
	bool bIsStartPiece = false;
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

	void NoteScaleOf(const FTransform& Transform)
	{
		const double Scale = Transform.GetScale3D().X;
		ShortestScale = FMath::Min(ShortestScale, Scale);
		LongestScale = FMath::Max(LongestScale, Scale);
	}

	void NoteScalesOf(const FShapeSummary& Other)
	{
		ShortestScale = FMath::Min(ShortestScale, Other.ShortestScale);
		LongestScale = FMath::Max(LongestScale, Other.LongestScale);
	}
};

struct FBuildPlan
{
	EBuildProblem Problem = EBuildProblem::None;
	TArray<FPlannedPiece> Pieces;
	FShapeSummary Summary;

	bool CanBuild() const { return Problem == EBuildProblem::None && Pieces.Num() > 0; }

	static FBuildPlan Failed(EBuildProblem Problem)
	{
		FBuildPlan Plan;
		Plan.Problem = Problem;
		return Plan;
	}
};
