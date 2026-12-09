#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct FRootSearch
{
	using FErrorAt = TFunctionRef<TOptional<double>(double)>;

	static TOptional<double> Between(FErrorAt ErrorAt, double Low, double High, double Tolerance);
	static TOptional<double> OutwardFrom(FErrorAt ErrorAt, double Start, double FirstStep, double Farthest, double Tolerance);
};
