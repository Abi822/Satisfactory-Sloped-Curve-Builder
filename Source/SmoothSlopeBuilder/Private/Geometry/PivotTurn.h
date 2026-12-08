#pragma once

#include "CoreMinimal.h"

struct FPivotTurn
{
	static FTransform Apply(const FTransform& Transform, const FVector& Pivot, const FQuat& Turn);
};
