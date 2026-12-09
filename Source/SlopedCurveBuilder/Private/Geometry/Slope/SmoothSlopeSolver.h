#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideProfile.h"
#include "Geometry/Common/SideView.h"

struct FSlopeShape : FTiltShape
{
	double HiddenSpare = 0.0;

	int32 SpareJoint() const { return (EaseInSteps - 1) + MiddleAtPeakCount() - 1; }
};

class FSmoothSlopeSolver
{
public:
	explicit FSmoothSlopeSolver(const FSideViewGap& InGap) : Gap(InGap) {}

	TOptional<FSlopeShape> FindGentlestShape() const;
	FSideProfile ProfileOf(const FSlopeShape& Shape) const;

	static double MiddleDipFor(double EaseInStep, double EaseOutStep);

private:
	struct FLanding
	{
		double Miss = 0.0;
		double Spare = 0.0;
		double LargestStep = 0.0;
		bool bEndsTuckUnder = true;
	};

	FLanding MeasureLanding(const FTiltShape& Shape) const;
	bool SolvePeakTilt(FSlopeShape& Shape) const;

	FSideViewGap Gap;
};
