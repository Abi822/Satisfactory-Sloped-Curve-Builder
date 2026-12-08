#pragma once

#include "CoreMinimal.h"

struct FSidePose;

struct FVerticalFrame
{
	FVector Origin = FVector::ZeroVector;
	FVector Along = FVector::ForwardVector;
	FQuat Heading = FQuat::Identity;
	double DownSign = 1.0;

	static FVerticalFrame Facing(const FVector& Origin, const FVector& Along, const FQuat& Heading, bool bSideViewPointsUp);

	FTransform Place(const FSidePose& Pose, double FoundationLength) const;
};
