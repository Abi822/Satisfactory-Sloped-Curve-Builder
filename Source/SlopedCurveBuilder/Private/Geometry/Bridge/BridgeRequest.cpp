#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"

bool FBridgeEnd::IsWithinLimits() const
{
	const bool bUsableTilt = FBuildLimits::IsFiniteWithin(TiltDegrees, FBuildLimits::MaxBridgeEndAngleDegrees);
	const bool bUsableFaceLean = FBuildLimits::IsFiniteWithin(FaceLeanDegrees, FBuildLimits::MaxBridgeEndAngleDegrees);
	return FBuildLimits::IsUsableLocation(TopEdge) && bUsableTilt && bUsableFaceLean;
}

bool FBridgeEnd::IsLevel() const
{
	return FMath::Max(FMath::Abs(TiltDegrees), FMath::Abs(FaceLeanDegrees)) <= FBuildLimits::BridgeLevelTiltDegrees;
}

bool FBridgeEnd::operator==(const FBridgeEnd &Other) const
{
	return TopEdge.Equals(Other.TopEdge, 0.01) && FMath::IsNearlyEqual(TiltDegrees, Other.TiltDegrees, 0.0001) && FMath::IsNearlyEqual(FaceLeanDegrees, Other.FaceLeanDegrees, 0.0001);
}

FArchive &operator<<(FArchive &Archive, FBridgeEnd &End)
{
	Archive << End.TopEdge;
	Archive << End.TiltDegrees;
	Archive << End.FaceLeanDegrees;
	return Archive;
}

FVector FBridgeRequest::Direction() const
{
	return FLevelDirections::FromYaw(YawDegrees);
}

FVector FBridgeRequest::EntryDirection() const
{
	const FVector Forward = Direction();
	return EndQuarterTurns == 0 ? Forward : FLevelDirections::RightOf(Forward) * static_cast<double>(EndQuarterTurns);
}

bool FBridgeRequest::IsWithinLimits() const
{
	const bool bUsableEnds = FMath::IsFinite(YawDegrees) && Start.IsWithinLimits() && End.IsWithinLimits() && FVector::Dist(Start.TopEdge, End.TopEdge) <= FBuildLimits::MaxLengthInPieces * PieceSize.Length;
	const bool bUsableTurn = EndQuarterTurns == 0 || (bBendsSideways && FMath::Abs(EndQuarterTurns) == 1);
	const bool bUsableShape = bUsableTurn && !(bArches && bBendsSideways);
	const bool bUsableLift = MiddleLiftSteps >= -FBuildLimits::MaxBridgeMiddleLiftSteps && MiddleLiftSteps <= FBuildLimits::MaxBridgeMiddleLiftSteps;
	const bool bUsableInset = FBuildLimits::IsFiniteWithin(UprightInset, FBuildLimits::MaxBridgeUprightInset);
	return bUsableEnds && bUsableShape && bUsableLift && bUsableInset && FBuildLimits::IsCountWithin(LaneCount, FBuildLimits::MaxLaneCount);
}

bool FBridgeRequest::operator==(const FBridgeRequest &Other) const
{
	return FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001) && Start == Other.Start && End == Other.End && bBendsSideways == Other.bBendsSideways && bArches == Other.bArches && EndQuarterTurns == Other.EndQuarterTurns && LaneCount == Other.LaneCount && bCanLeaveVertically == Other.bCanLeaveVertically && FMath::IsNearlyEqual(UprightInset, Other.UprightInset, 0.01) && MiddleLiftSteps == Other.MiddleLiftSteps && PieceSize == Other.PieceSize;
}

FArchive &operator<<(FArchive &Archive, FBridgeRequest &Request)
{
	Archive << Request.YawDegrees;
	Archive << Request.Start;
	Archive << Request.End;
	Archive << Request.bBendsSideways;
	Archive << Request.bArches;
	Archive << Request.EndQuarterTurns;
	Archive << Request.LaneCount;
	Archive << Request.bCanLeaveVertically;
	Archive << Request.UprightInset;
	Archive << Request.MiddleLiftSteps;
	return Archive;
}
