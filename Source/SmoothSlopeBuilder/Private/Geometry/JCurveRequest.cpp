#include "Geometry/JCurveRequest.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FVector FJCurveRequest::Direction() const
{
	return FLevelDirections::OfGridSide(YawDegrees, ExitSide);
}

FQuat FJCurveRequest::TurnIntoPlace() const
{
	if (FormsArch())
	{
		return FQuat(FVector::CrossProduct(Direction(), FVector::UpVector).GetSafeNormal(), UE_DOUBLE_HALF_PI);
	}
	switch (Placement)
	{
	case ECurvePlacement::HorizontalLeft:
		return FQuat(Direction(), UE_DOUBLE_HALF_PI);
	case ECurvePlacement::HorizontalRight:
		return FQuat(Direction(), -UE_DOUBLE_HALF_PI);
	default:
		return FQuat::Identity;
	}
}

ESlopeProblem FJCurveRequest::TooShortProblem() const
{
	if (IsHorizontal())
	{
		return ESlopeProblem::SidewaysCurveTooShort;
	}
	return FormsArch() ? ESlopeProblem::ArchTooNarrow : ESlopeProblem::JCurveTooShort;
}

bool FJCurveRequest::IsWithinLimits() const
{
	const double MaxEndDrop = FSlopeLimits::MaxEndHeightSteps * FSlopeLimits::EndHeightStep + 1.0;
	return LaneCount >= 1 && LaneCount <= FSlopeLimits::MaxLaneCount
		&& ExitSide >= 0 && ExitSide <= 3
		&& BendInFoundations >= 1 && BendInFoundations <= FSlopeLimits::MaxJCurveBendInFoundations
		&& ReachInFoundations >= BendInFoundations && ReachInFoundations <= FSlopeLimits::MaxLengthInFoundations
		&& FMath::IsFinite(EndDrop) && FMath::Abs(EndDrop) <= MaxEndDrop
		&& static_cast<uint8>(Placement) <= static_cast<uint8>(ECurvePlacement::HorizontalRight)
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
		&& bBendsBackOver == Other.bBendsBackOver
		&& bOpensDown == Other.bOpensDown
		&& Placement == Other.Placement
		&& PieceSize == Other.PieceSize;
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
	Archive << Request.bBendsBackOver;
	uint8 PlacementByte = static_cast<uint8>(Request.Placement);
	Archive << PlacementByte;
	Request.Placement = static_cast<ECurvePlacement>(PlacementByte);
	Archive << Request.bOpensDown;
	return Archive;
}
