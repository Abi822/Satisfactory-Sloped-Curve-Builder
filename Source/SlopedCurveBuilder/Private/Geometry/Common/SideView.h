#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/BuildPlan.h"

struct FSideViewGap
{
	static constexpr double AngleTolerance = 1.e-9;

	double Span = 0.0;
	double Drop = 0.0;
	double StartTilt = 0.0;
	double EndTilt = 0.0;
	double StartFaceLean = 0.0;
	double EndFaceLean = 0.0;
	double PieceLength = 800.0;
	double PieceThickness = 100.0;
	double LowestPeakTilt = -FMath::DegreesToRadians(FBuildLimits::BridgeMaxTiltDegrees);
	double HighestPeakTilt = FMath::DegreesToRadians(FBuildLimits::BridgeMaxTiltDegrees);
	bool bSharesSagOverlap = false;
	double LargestAllowedStep = UE_DOUBLE_PI;
	double LargestAllowedStartStep = UE_DOUBLE_PI;

	FVector2D EndPoint() const { return FVector2D(Span, Drop); }
	double StraightDistance() const { return FMath::Sqrt(Span * Span + Drop * Drop); }
	double StraightTilt() const { return FMath::Atan2(Drop, Span); }
	void EndInQuarterTurn();

	double TuckLength(double OpeningAngle) const { return PieceThickness * FMath::Tan(OpeningAngle); }
	double OpeningAtStart(double FirstTilt) const { return StartFaceLean - FirstTilt; }
	double OpeningAtEnd(double LastTilt) const { return LastTilt - EndFaceLean; }
	bool CanTuckUnderStart(double FirstTilt) const { return FirstTilt <= StartTilt + AngleTolerance; }
	bool CanTuckUnderEnd(double LastTilt) const { return LastTilt >= EndTilt - AngleTolerance; }
};

struct FSideDirection
{
	static FVector2D Along(double Tilt) { return FVector2D(FMath::Cos(Tilt), FMath::Sin(Tilt)); }
	static FVector2D IntoPiece(double Tilt) { return FVector2D(-FMath::Sin(Tilt), FMath::Cos(Tilt)); }
	static FVector2D SumAlongSteps(double FromTilt, double Step, int32 Count);
};

struct FTiltShape
{
	int32 PieceCount = 0;
	int32 MiddleCount = 0;
	int32 EaseInSteps = 0;
	double PeakTilt = 0.0;
	double LargestStep = 0.0;

	int32 EaseOutSteps() const { return PieceCount - MiddleCount - EaseInSteps + 2; }
	double EaseInStep(const FSideViewGap &Gap) const { return (PeakTilt - Gap.StartTilt) / EaseInSteps; }
	double EaseOutStep(const FSideViewGap &Gap) const { return (Gap.EndTilt - PeakTilt) / EaseOutSteps(); }
	int32 MiddleAtPeakCount() const { return (MiddleCount + 1) / 2; }
	bool StartsGentlyEnough(const FSideViewGap &Gap) const { return FMath::Abs(EaseInStep(Gap)) <= Gap.LargestAllowedStartStep + FSideViewGap::AngleTolerance; }

	TArray<double> PieceTilts(const FSideViewGap &Gap, double MiddleDip) const;
	FShapeSummary Summarize() const;
};
