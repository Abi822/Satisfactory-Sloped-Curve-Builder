#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideShape.h"
#include "Geometry/Common/SideView.h"

struct FBridgeStretch
{
	FVector Origin = FVector::ZeroVector;
	FSideViewGap Gap;
	bool bLeavesVertically = false;
	FSideShape Shape;

	double MiddleHeight() const { return Origin.Z - Shape.DropAt(0.5 * Gap.Span); }
};
