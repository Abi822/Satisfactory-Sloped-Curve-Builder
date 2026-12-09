#pragma once

#include "CoreMinimal.h"

struct FRounding
{
	static double ToTenths(double Value) { return FMath::RoundToDouble(Value * 10.0) / 10.0; }
	static double ToThousandths(double Value) { return FMath::RoundToDouble(Value * 1000.0) / 1000.0; }
	static FVector ToTenths(const FVector& Value) { return FVector(ToTenths(Value.X), ToTenths(Value.Y), ToTenths(Value.Z)); }
};
