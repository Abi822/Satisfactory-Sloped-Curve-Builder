#pragma once

#include "CoreMinimal.h"

struct FBuildLimits
{
	static constexpr int32 MaxLengthInPieces = 128;
	static constexpr int32 MinTiltedLengthInPieces = 4;
	static constexpr int32 MaxLaneCount = 32;
	static constexpr double EndHeightStep = 100.0;
	static constexpr int32 MaxEndHeightSteps = 200;
	static constexpr double MaxEndDrop = MaxEndHeightSteps * EndHeightStep + 1.0;
	static constexpr double DefaultPeakTiltDegrees = 40.0;
	static constexpr double SteepestPeakTiltDegrees = 60.0;
	static constexpr double MiddleDipDegrees = 0.05;
	static constexpr double MaxRampStepDegrees = 10.0;
	static constexpr double MaxRampTiltDegrees = 60.0;
	static constexpr double MaxRampDrop = 100000.0;
	static constexpr double BridgeTargetStepDegrees = 2.5;
	static constexpr double BridgeShortestScale = 1.0 / 3.0;
	static constexpr double BridgeMaxTiltDegrees = 60.0;
	static constexpr double BridgeSteepestTiltDegrees = 90.0;
	static constexpr double MaxBridgeEndAngleDegrees = 89.0;
	static constexpr double BridgeInLineTolerance = 50.0;
	static constexpr double BridgeLevelHeightTolerance = 1.0;
	static constexpr double BridgeLevelTiltDegrees = 0.05;
	static constexpr double BridgeSideShiftMaxStepDegrees = 6.0;
	static constexpr double BridgeVerticalLeaveMaxStartStepDegrees = 22.5;
	static constexpr int32 MaxBridgeMiddleLiftSteps = 1000;
	static constexpr double MaxBridgeUprightInset = 1000.0;
	static constexpr int32 MaxTurnSizeInPieces = 64;
	static constexpr int32 MaxTurnPieces = 128;
	static constexpr double MaxTurnJointDegrees = 30.0;
	static constexpr double TurnShortestScale = 1.0 / 3.0;
	static constexpr double TurnLongestScale = 3.0;
	static constexpr int32 MaxBendInPieces = 16;
	static constexpr double MaxCoordinate = 1.e7;

	static bool IsCountWithin(int32 Count, int32 Largest) { return Count >= 1 && Count <= Largest; }
	static bool IsFiniteWithin(double Value, double Largest) { return FMath::IsFinite(Value) && FMath::Abs(Value) <= Largest; }
	static bool IsUsableLocation(const FVector &Location) { return !Location.ContainsNaN() && Location.GetAbsMax() < MaxCoordinate; }
	static int32 ClampEndHeightSteps(int32 Steps) { return FMath::Clamp(Steps, -MaxEndHeightSteps, MaxEndHeightSteps); }
};
