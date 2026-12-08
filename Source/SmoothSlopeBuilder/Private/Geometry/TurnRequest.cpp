#include "Geometry/TurnRequest.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FVector FTurnRequest::Direction() const
{
	return FLevelDirections::OfGridSide(YawDegrees, ExitSide);
}

bool FTurnRequest::IsWithinLimits() const
{
	return LaneCount >= 1 && LaneCount <= FSlopeLimits::MaxLaneCount
		&& ExitSide >= 0 && ExitSide <= 3
		&& AheadCount >= 1 && AheadCount <= FSlopeLimits::MaxTurnSizeInFoundations
		&& AsideCount >= 1 && AsideCount <= FSlopeLimits::MaxTurnSizeInFoundations
		&& FMath::IsFinite(YawDegrees)
		&& !StartPivot.ContainsNaN()
		&& StartPivot.GetAbsMax() < FSlopeLimits::MaxCoordinate;
}

bool FTurnRequest::operator==(const FTurnRequest& Other) const
{
	return StartPivot.Equals(Other.StartPivot, 0.01)
		&& FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001)
		&& ExitSide == Other.ExitSide
		&& bTurnsRight == Other.bTurnsRight
		&& AheadCount == Other.AheadCount
		&& AsideCount == Other.AsideCount
		&& LaneCount == Other.LaneCount
		&& Foundation == Other.Foundation;
}

FArchive& operator<<(FArchive& Archive, FTurnRequest& Request)
{
	Archive << Request.StartPivot;
	Archive << Request.YawDegrees;
	Archive << Request.ExitSide;
	Archive << Request.bTurnsRight;
	Archive << Request.AheadCount;
	Archive << Request.AsideCount;
	Archive << Request.LaneCount;
	return Archive;
}
