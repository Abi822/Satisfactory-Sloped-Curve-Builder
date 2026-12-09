#pragma once

#include "CoreMinimal.h"

struct FSidePose;

struct FVerticalFrame
{
	FVerticalFrame(const FVector &InOrigin, const FVector &InAlong, const FQuat &InHeading, bool bSideViewPointsUp = false);

	FTransform Place(const FSidePose &Pose, double PieceLength) const;

private:
	FVector Origin;
	FVector Along;
	FQuat Heading;
	double DownSign;
};
