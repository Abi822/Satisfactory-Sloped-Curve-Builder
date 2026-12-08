#pragma once

#include "CoreMinimal.h"

struct FSlopeLimits
{
	static constexpr int32 MaxLengthInFoundations = 128;
	static constexpr int32 MinTiltedLengthInFoundations = 4;
	static constexpr int32 MaxLaneCount = 4;
	static constexpr double EndHeightStep = 100.0;
	static constexpr int32 MaxEndHeightSteps = 200;
	static constexpr double MaxPeakTiltDegrees = 40.0;
	static constexpr double MiddleDipDegrees = 0.05;
	static constexpr double MaxRampStepDegrees = 10.0;
	static constexpr double MaxRampTiltDegrees = 60.0;
	static constexpr double MaxRampDrop = 100000.0;
	static constexpr double BridgeTargetStepDegrees = 2.5;
	static constexpr double BridgeShortestScale = 1.0 / 3.0;
	static constexpr double BridgeMaxTiltDegrees = 60.0;
	static constexpr double MaxBridgeEndAngleDegrees = 89.0;
	static constexpr double MaxCoordinate = 1.e7;
};
