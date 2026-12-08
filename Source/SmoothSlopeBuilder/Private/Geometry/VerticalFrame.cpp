#include "Geometry/VerticalFrame.h"

#include "Geometry/SideProfile.h"

FVerticalFrame FVerticalFrame::Facing(const FVector& Origin, const FVector& Along, const FQuat& Heading, bool bSideViewPointsUp)
{
	FVerticalFrame Frame;
	Frame.Origin = Origin;
	Frame.Along = Along;
	Frame.Heading = Heading;
	Frame.DownSign = bSideViewPointsUp ? -1.0 : 1.0;
	return Frame;
}

FTransform FVerticalFrame::Place(const FSidePose& Pose, double FoundationLength) const
{
	const FVector Location = Origin + Along * Pose.Pivot.X - FVector::UpVector * (DownSign * Pose.Pivot.Y);
	const FVector TiltAxis = FVector::CrossProduct(FVector::UpVector, Along);
	const FQuat Rotation = FQuat(TiltAxis, DownSign * Pose.Tilt) * Heading;
	return FTransform(Rotation, Location, FVector(Pose.Length / FoundationLength, 1.0, 1.0));
}
