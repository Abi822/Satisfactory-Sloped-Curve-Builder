#pragma once

#include "CoreMinimal.h"

struct FFoundationDimensions
{
	double Size = 800.0;
	double Height = 100.0;

	double ClampedSize() const { return FMath::Max(Size, 50.0); }
	double ClampedHeight() const { return FMath::Max(Height, 1.0); }

	bool operator==(const FFoundationDimensions& Other) const
	{
		return FMath::IsNearlyEqual(Size, Other.Size, 0.01) && FMath::IsNearlyEqual(Height, Other.Height, 0.01);
	}
};
