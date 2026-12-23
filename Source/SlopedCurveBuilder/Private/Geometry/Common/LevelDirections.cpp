#include "Geometry/Common/LevelDirections.h"

FVector FLevelDirections::FromYaw(double YawDegrees)
{
	const double Radians = FMath::DegreesToRadians(YawDegrees);
	return FVector(FMath::Cos(Radians), FMath::Sin(Radians), 0.0);
}

FQuat FLevelDirections::Heading(double YawDegrees)
{
	return FRotator(0.0, YawDegrees, 0.0).Quaternion();
}

double FLevelDirections::YawOf(const FVector &Direction)
{
	return FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
}

FVector FLevelDirections::OfGridSide(double YawDegrees, int32 Side)
{
	return FromYaw(YawDegrees + 90.0 * Side);
}

FLevelDirections::FFourDirections FLevelDirections::GridAround(double YawDegrees)
{
	FFourDirections Sides;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		Sides.Add(OfGridSide(YawDegrees, Side));
	}
	return Sides;
}

FVector FLevelDirections::RightOf(const FVector &Direction)
{
	return FVector(-Direction.Y, Direction.X, 0.0);
}

FVector FLevelDirections::LevelPart(const FVector &Vector)
{
	return FVector(Vector.X, Vector.Y, 0.0).GetSafeNormal();
}

int32 FLevelDirections::IndexOfMostAligned(TConstArrayView<FVector> Candidates, const FVector &Direction)
{
	int32 BestIndex = 0;
	double BestAlignment = -TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const double Alignment = FVector::DotProduct(Candidates[Index], Direction);
		if (Alignment > BestAlignment)
		{
			BestAlignment = Alignment;
			BestIndex = Index;
		}
	}
	return BestIndex;
}
