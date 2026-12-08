#include "Geometry/JCurveRequest.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FVector FJCurveRequest::Direction() const
{
	return FLevelDirections::OfGridSide(YawDegrees, ExitSide);
}

bool FJCurveRequest::IsWithinLimits() const
{
	const double MaxEndDrop = FSlopeLimits::MaxEndHeightSteps * FSlopeLimits::EndHeightStep + 1.0;
	return LaneCount >= 1 && LaneCount <= FSlopeLimits::MaxLaneCount
		&& ExitSide >= 0 && ExitSide <= 3
		&& BendInFoundations >= 1 && BendInFoundations <= FSlopeLimits::MaxJCurveBendInFoundations
		&& ReachInFoundations >= BendInFoundations && ReachInFoundations <= FSlopeLimits::MaxLengthInFoundations
		&& FMath::IsFinite(EndDrop) && FMath::Abs(EndDrop) <= MaxEndDrop
		&& FMath::IsFinite(YawDegrees)
		&& !StartPivot.ContainsNaN()
		&& StartPivot.GetAbsMax() < FSlopeLimits::MaxCoordinate;
}

bool FJCurveRequest::operator==(const FJCurveRequest& Other) const
{
	return StartPivot.Equals(Other.StartPivot, 0.01)
		&& FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001)
		&& ExitSide == Other.ExitSide
		&& ReachInFoundations == Other.ReachInFoundations
		&& BendInFoundations == Other.BendInFoundations
		&& FMath::IsNearlyEqual(EndDrop, Other.EndDrop, 0.01)
		&& LaneCount == Other.LaneCount
		&& Foundation == Other.Foundation;
}

FArchive& operator<<(FArchive& Archive, FJCurveRequest& Request)
{
	Archive << Request.StartPivot;
	Archive << Request.YawDegrees;
	Archive << Request.ExitSide;
	Archive << Request.ReachInFoundations;
	Archive << Request.BendInFoundations;
	Archive << Request.EndDrop;
	Archive << Request.LaneCount;
	return Archive;
}
