#include "Geometry/SlopeRequest.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FVector FSlopeRequest::Direction() const
{
	return FLevelDirections::OfGridSide(YawDegrees, ExitSide);
}

bool FSlopeRequest::IsWithinLimits() const
{
	const double MaxEndDrop = bEndsOnRamp
		? FSlopeLimits::MaxRampDrop
		: FSlopeLimits::MaxEndHeightSteps * FSlopeLimits::EndHeightStep + 1.0;
	const double MaxRampEdgeDistance = FSlopeLimits::MaxLengthInFoundations * PieceSize.Length;

	return LaneCount >= 1 && LaneCount <= FSlopeLimits::MaxLaneCount
		&& ExitSide >= 0 && ExitSide <= 3
		&& LengthInFoundations >= 1 && LengthInFoundations <= FSlopeLimits::MaxLengthInFoundations
		&& FMath::IsFinite(EndDrop) && FMath::Abs(EndDrop) <= MaxEndDrop
		&& FMath::IsFinite(RampEdgeDistance) && RampEdgeDistance >= 0.0 && RampEdgeDistance <= MaxRampEdgeDistance
		&& FMath::IsFinite(RampTiltDegrees) && FMath::Abs(RampTiltDegrees) <= FSlopeLimits::MaxRampTiltDegrees
		&& FMath::IsFinite(MaxTiltDegrees) && MaxTiltDegrees > 0.0 && MaxTiltDegrees <= FSlopeLimits::SteepestPeakTiltDegrees
		&& FMath::IsFinite(YawDegrees)
		&& !StartPivot.ContainsNaN();
}

bool FSlopeRequest::operator==(const FSlopeRequest& Other) const
{
	return StartPivot.Equals(Other.StartPivot, 0.01)
		&& FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001)
		&& ExitSide == Other.ExitSide
		&& LengthInFoundations == Other.LengthInFoundations
		&& FMath::IsNearlyEqual(EndDrop, Other.EndDrop, 0.01)
		&& LaneCount == Other.LaneCount
		&& bEndsOnRamp == Other.bEndsOnRamp
		&& FMath::IsNearlyEqual(RampEdgeDistance, Other.RampEdgeDistance, 0.01)
		&& FMath::IsNearlyEqual(RampTiltDegrees, Other.RampTiltDegrees, 0.0001)
		&& FMath::IsNearlyEqual(MaxTiltDegrees, Other.MaxTiltDegrees, 0.0001)
		&& PieceSize == Other.PieceSize;
}

FArchive& operator<<(FArchive& Archive, FSlopeRequest& Request)
{
	Archive << Request.StartPivot;
	Archive << Request.YawDegrees;
	Archive << Request.ExitSide;
	Archive << Request.LengthInFoundations;
	Archive << Request.EndDrop;
	Archive << Request.LaneCount;
	Archive << Request.bEndsOnRamp;
	Archive << Request.RampEdgeDistance;
	Archive << Request.RampTiltDegrees;
	Archive << Request.MaxTiltDegrees;
	return Archive;
}
