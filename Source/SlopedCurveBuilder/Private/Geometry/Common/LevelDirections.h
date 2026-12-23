#pragma once

#include "CoreMinimal.h"

struct FLevelDirections
{
	using FFourDirections = TArray<FVector, TFixedAllocator<4>>;

	static FVector FromYaw(double YawDegrees);
	static FQuat Heading(double YawDegrees);
	static double YawOf(const FVector &Direction);
	static FVector OfGridSide(double YawDegrees, int32 Side);
	static FFourDirections GridAround(double YawDegrees);
	static FVector RightOf(const FVector &Direction);
	static FVector LevelPart(const FVector &Vector);
	static int32 IndexOfMostAligned(TConstArrayView<FVector> Candidates, const FVector &Direction);
};
