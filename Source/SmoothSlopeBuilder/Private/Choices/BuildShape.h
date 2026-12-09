#pragma once

#include "CoreMinimal.h"

enum class EBuildShape : uint8
{
	None,
	SmoothSlope,
	SmoothBridge,
	SmoothTurn,
	JCurve,
	CCurve,
};
