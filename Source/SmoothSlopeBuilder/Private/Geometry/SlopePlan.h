#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopeProblem.h"

struct FPlannedFoundation
{
	FTransform Transform;
	bool bIsStartFoundation = false;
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
};

struct FSlopePlan
{
	ESlopeProblem Problem = ESlopeProblem::None;
	TArray<FPlannedFoundation> Foundations;
	FShapeSummary Summary;

	bool CanBuild() const { return Problem == ESlopeProblem::None && Foundations.Num() > 0; }

	static FSlopePlan Failed(ESlopeProblem Problem)
	{
		FSlopePlan Plan;
		Plan.Problem = Problem;
		return Plan;
	}
};
