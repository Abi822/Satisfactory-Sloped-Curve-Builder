#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"

namespace BridgeRequestChecks
{
	bool IsUsableAngle(double Degrees)
	{
		return FMath::IsFinite(Degrees) && FMath::Abs(Degrees) <= FBuildLimits::MaxBridgeEndAngleDegrees;
	}
}

bool FBridgeEnd::IsWithinLimits() const
{
	return !TopEdge.ContainsNaN()
		&& TopEdge.GetAbsMax() < FBuildLimits::MaxCoordinate
		&& BridgeRequestChecks::IsUsableAngle(TiltDegrees)
		&& BridgeRequestChecks::IsUsableAngle(FaceLeanDegrees);
}

bool FBridgeEnd::IsLevel() const
{
	return FMath::Abs(TiltDegrees) <= FBuildLimits::BridgeLevelTiltDegrees
		&& FMath::Abs(FaceLeanDegrees) <= FBuildLimits::BridgeLevelTiltDegrees;
}

bool FBridgeEnd::operator==(const FBridgeEnd& Other) const
{
	return TopEdge.Equals(Other.TopEdge, 0.01)
		&& FMath::IsNearlyEqual(TiltDegrees, Other.TiltDegrees, 0.0001)
		&& FMath::IsNearlyEqual(FaceLeanDegrees, Other.FaceLeanDegrees, 0.0001);
}

FArchive& operator<<(FArchive& Archive, FBridgeEnd& End)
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
	return FMath::IsFinite(YawDegrees)
		&& Start.IsWithinLimits()
		&& End.IsWithinLimits()
		&& EndQuarterTurns >= -1 && EndQuarterTurns <= 1
		&& (bBendsSideways || EndQuarterTurns == 0)
		&& !(bArches && bBendsSideways)
		&& LaneCount >= 1 && LaneCount <= FBuildLimits::MaxLaneCount
		&& FMath::Abs(MiddleLiftSteps) <= FBuildLimits::MaxBridgeMiddleLiftSteps
		&& FMath::IsFinite(UprightInset) && FMath::Abs(UprightInset) <= FBuildLimits::MaxBridgeUprightInset
		&& FVector::Dist(Start.TopEdge, End.TopEdge) <= FBuildLimits::MaxLengthInPieces * PieceSize.Length;
}

bool FBridgeRequest::operator==(const FBridgeRequest& Other) const
{
	return FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001)
		&& Start == Other.Start
		&& End == Other.End
		&& bBendsSideways == Other.bBendsSideways
		&& bArches == Other.bArches
		&& EndQuarterTurns == Other.EndQuarterTurns
		&& LaneCount == Other.LaneCount
		&& bCanLeaveVertically == Other.bCanLeaveVertically
		&& FMath::IsNearlyEqual(UprightInset, Other.UprightInset, 0.01)
		&& MiddleLiftSteps == Other.MiddleLiftSteps
		&& PieceSize == Other.PieceSize;
}

FArchive& operator<<(FArchive& Archive, FBridgeRequest& Request)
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
