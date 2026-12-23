#include "Geometry/Slope/SlopeRequest.h"

bool FSlopeRequest::IsLevelRow() const
{
	return !bEndsOnRamp && FMath::Abs(EndDrop) < 0.5;
}

double FSlopeRequest::EndEdgeDistance() const
{
	return bEndsOnRamp ? RampEdgeDistance : (LengthInPieces - 0.5) * PieceSize.ClampedLength();
}

bool FSlopeRequest::IsWithinLimits() const
{
	const bool bUsableEnd = FBuildLimits::IsCountWithin(LengthInPieces, FBuildLimits::MaxLengthInPieces) && FBuildLimits::IsFiniteWithin(EndDrop, bEndsOnRamp ? FBuildLimits::MaxRampDrop : FBuildLimits::MaxEndDrop);
	const bool bUsableRamp = RampEdgeDistance >= 0.0 && FBuildLimits::IsFiniteWithin(RampEdgeDistance, FBuildLimits::MaxLengthInPieces * PieceSize.Length) && FBuildLimits::IsFiniteWithin(RampTiltDegrees, FBuildLimits::MaxRampTiltDegrees);
	const bool bUsableTilt = MaxTiltDegrees > 0.0 && FBuildLimits::IsFiniteWithin(MaxTiltDegrees, FBuildLimits::SteepestPeakTiltDegrees);
	return IsStartWithinLimits() && bUsableEnd && bUsableRamp && bUsableTilt;
}

bool FSlopeRequest::operator==(const FSlopeRequest &Other) const
{
	return HasSameStartAs(Other) && LengthInPieces == Other.LengthInPieces && FMath::IsNearlyEqual(EndDrop, Other.EndDrop, 0.01) && bEndsOnRamp == Other.bEndsOnRamp && FMath::IsNearlyEqual(RampEdgeDistance, Other.RampEdgeDistance, 0.01) && FMath::IsNearlyEqual(RampTiltDegrees, Other.RampTiltDegrees, 0.0001) && FMath::IsNearlyEqual(MaxTiltDegrees, Other.MaxTiltDegrees, 0.0001);
}

FArchive &operator<<(FArchive &Archive, FSlopeRequest &Request)
{
	Request.SerializeStart(Archive);
	Archive << Request.LengthInPieces;
	Archive << Request.EndDrop;
	Archive << Request.bEndsOnRamp;
	Archive << Request.RampEdgeDistance;
	Archive << Request.RampTiltDegrees;
	Archive << Request.MaxTiltDegrees;
	return Archive;
}
