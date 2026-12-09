#include "Geometry/Common/VerticalFrame.h"

#include "Geometry/Common/SideProfile.h"

FVerticalFrame::FVerticalFrame(const FVector& InOrigin, const FVector& InAlong, const FQuat& InHeading, bool bSideViewPointsUp)
	: Origin(InOrigin)
	, Along(InAlong)
	, Heading(InHeading)
	, DownSign(bSideViewPointsUp ? -1.0 : 1.0)
{
}

FTransform FVerticalFrame::Place(const FSidePose& Pose, double PieceLength) const
{
	const FVector Location = Origin + Along * Pose.Pivot.X - FVector::UpVector * (DownSign * Pose.Pivot.Y);
	const FVector TiltAxis = FVector::CrossProduct(FVector::UpVector, Along);
	const FQuat Rotation = FQuat(TiltAxis, DownSign * Pose.Tilt) * Heading;
	return FTransform(Rotation, Location, FVector(Pose.Length / PieceLength, 1.0, 1.0));
}
