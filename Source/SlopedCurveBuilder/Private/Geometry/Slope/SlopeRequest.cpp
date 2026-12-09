#include "Geometry/Slope/SlopeRequest.h"

bool FSlopeRequest::IsWithinLimits() const
{
	const double MaxEndDrop = bEndsOnRamp
		? FBuildLimits::MaxRampDrop
		: FBuildLimits::MaxEndHeightSteps * FBuildLimits::EndHeightStep + 1.0;
	const double MaxRampEdgeDistance = FBuildLimits::MaxLengthInPieces * PieceSize.Length;

	return IsStartWithinLimits()
		&& LengthInPieces >= 1 && LengthInPieces <= FBuildLimits::MaxLengthInPieces
		&& FMath::IsFinite(EndDrop) && FMath::Abs(EndDrop) <= MaxEndDrop
		&& FMath::IsFinite(RampEdgeDistance) && RampEdgeDistance >= 0.0 && RampEdgeDistance <= MaxRampEdgeDistance
		&& FMath::IsFinite(RampTiltDegrees) && FMath::Abs(RampTiltDegrees) <= FBuildLimits::MaxRampTiltDegrees
		&& FMath::IsFinite(MaxTiltDegrees) && MaxTiltDegrees > 0.0 && MaxTiltDegrees <= FBuildLimits::SteepestPeakTiltDegrees;
}

bool FSlopeRequest::operator==(const FSlopeRequest& Other) const
{
	return HasSameStartAs(Other)
		&& LengthInPieces == Other.LengthInPieces
		&& FMath::IsNearlyEqual(EndDrop, Other.EndDrop, 0.01)
		&& bEndsOnRamp == Other.bEndsOnRamp
		&& FMath::IsNearlyEqual(RampEdgeDistance, Other.RampEdgeDistance, 0.01)
		&& FMath::IsNearlyEqual(RampTiltDegrees, Other.RampTiltDegrees, 0.0001)
		&& FMath::IsNearlyEqual(MaxTiltDegrees, Other.MaxTiltDegrees, 0.0001);
}

FArchive& operator<<(FArchive& Archive, FSlopeRequest& Request)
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
