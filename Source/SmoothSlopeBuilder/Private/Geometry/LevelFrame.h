#pragma once

#include "CoreMinimal.h"

struct FLevelFrame
{
	FVector Origin = FVector::ZeroVector;
	FVector Along = FVector::ForwardVector;
	FVector Inward = FVector::RightVector;
	double AlongYawDegrees = 0.0;
	double TurnSign = 1.0;

	static FLevelFrame Turning(const FVector& Origin, const FVector& Along, double TurnSign);

	FVector Locate(const FVector2D& Point) const;
	FTransform Place(const FVector2D& Centre, double Heading, double Length, double FoundationLength) const;
};
