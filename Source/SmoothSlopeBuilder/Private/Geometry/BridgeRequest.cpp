#include "Geometry/BridgeRequest.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

namespace BridgeRequestChecks
{
	bool IsUsableAngle(double Degrees)
	{
		return FMath::IsFinite(Degrees) && FMath::Abs(Degrees) <= FSlopeLimits::MaxBridgeEndAngleDegrees;
	}
}

bool FBridgeEnd::IsWithinLimits() const
{
	return !TopEdge.ContainsNaN()
		&& TopEdge.GetAbsMax() < FSlopeLimits::MaxCoordinate
		&& BridgeRequestChecks::IsUsableAngle(TiltDegrees)
		&& BridgeRequestChecks::IsUsableAngle(FaceLeanDegrees);
}

bool FBridgeEnd::IsLevel() const
{
	return FMath::Abs(TiltDegrees) <= FSlopeLimits::BridgeLevelTiltDegrees
		&& FMath::Abs(FaceLeanDegrees) <= FSlopeLimits::BridgeLevelTiltDegrees;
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

bool FBridgeRequest::IsWithinLimits() const
{
	return FMath::IsFinite(YawDegrees)
		&& Start.IsWithinLimits()
		&& End.IsWithinLimits()
		&& EndQuarterTurns >= -1 && EndQuarterTurns <= 1
		&& (bBendsSideways || EndQuarterTurns == 0)
		&& FVector::Dist(Start.TopEdge, End.TopEdge) <= FSlopeLimits::MaxLengthInFoundations * Foundation.Size;
}

bool FBridgeRequest::operator==(const FBridgeRequest& Other) const
{
	return FMath::IsNearlyEqual(YawDegrees, Other.YawDegrees, 0.001)
		&& Start == Other.Start
		&& End == Other.End
		&& bBendsSideways == Other.bBendsSideways
		&& EndQuarterTurns == Other.EndQuarterTurns
		&& Foundation == Other.Foundation;
}

FArchive& operator<<(FArchive& Archive, FBridgeRequest& Request)
{
	Archive << Request.YawDegrees;
	Archive << Request.Start;
	Archive << Request.End;
	Archive << Request.bBendsSideways;
	Archive << Request.EndQuarterTurns;
	return Archive;
}
