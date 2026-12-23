#include "Geometry/Common/PlacedStartRequest.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"

FVector FPlacedStartRequest::Direction() const
{
	return FLevelDirections::OfGridSide(YawDegrees, ExitSide);
}

FTransform FPlacedStartRequest::StartTransform() const
{
	return FTransform(FLevelDirections::Heading(YawDegrees), StartPivot);
}

bool FPlacedStartRequest::IsStartWithinLimits() const
{
	return FBuildLimits::IsCountWithin(LaneCount, FBuildLimits::MaxLaneCount) && ExitSide >= 0 && ExitSide <= 3 && FMath::IsFinite(YawDegrees) && FBuildLimits::IsUsableLocation(StartPivot);
}

bool FPlacedStartRequest::HasSameStartAs(const FPlacedStartRequest &Other) const
{
	return StartPivot.Equals(Other.StartPivot, 0.01) && FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001) && ExitSide == Other.ExitSide && LaneCount == Other.LaneCount && PieceSize == Other.PieceSize;
}

void FPlacedStartRequest::SerializeStart(FArchive &Archive)
{
	Archive << StartPivot;
	Archive << YawDegrees;
	Archive << ExitSide;
	Archive << LaneCount;
}
