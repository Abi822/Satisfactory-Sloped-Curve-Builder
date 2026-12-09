#pragma once

#include "CoreMinimal.h"

struct FPieceSize
{
	double Length = 800.0;
	double Width = 800.0;
	double Thickness = 100.0;

	double ClampedLength() const { return FMath::Max(Length, 50.0); }
	double ClampedWidth() const { return FMath::Max(Width, 50.0); }
	double ClampedThickness() const { return FMath::Max(Thickness, 1.0); }

	bool operator==(const FPieceSize& Other) const
	{
		return FMath::IsNearlyEqual(Length, Other.Length, 0.01)
			&& FMath::IsNearlyEqual(Width, Other.Width, 0.01)
			&& FMath::IsNearlyEqual(Thickness, Other.Thickness, 0.01);
	}
};
