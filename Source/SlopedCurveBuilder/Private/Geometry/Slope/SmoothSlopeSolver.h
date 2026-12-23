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
	explicit FSmoothSlopeSolver(const FSideViewGap &InGap);

	TOptional<FSlopeShape> FindGentlestShape() const;
	FSideLayout LayOut(const FSlopeShape &Shape) const;

private:
	struct FLanding
	{
		double Miss = 0.0;
		double Spare = 0.0;
		double LargestStep = 0.0;
		bool bEndsTuckUnder = true;
	};

	static double MiddleDipFor(double EaseInStep, double EaseOutStep);
	FLanding MeasureLanding(const FTiltShape &Shape) const;
	bool SolvePeakTilt(FSlopeShape &Shape) const;
	int32 LikelyEaseInSteps(int32 EaseSteps) const;
	double SmallestPossibleStep(int32 EaseInSteps, int32 EaseOutSteps) const;
	bool ImproveWithMiddle(int32 PieceCount, int32 MiddleCount, TOptional<FSlopeShape> &Best) const;
	TOptional<FSlopeShape> GentlestShapeOf(int32 PieceCount) const;

	FSideViewGap Gap;
};
