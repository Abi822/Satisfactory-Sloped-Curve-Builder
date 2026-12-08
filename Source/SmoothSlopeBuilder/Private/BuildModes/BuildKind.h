#pragma once

#include "CoreMinimal.h"

enum class EBuildKind : uint8
{
	None,
	SmoothSlope,
	SmoothBridge,
	SmoothTurn,
	JCurve,
	CCurve,
};
