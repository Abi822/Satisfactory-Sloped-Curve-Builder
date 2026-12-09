#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Slope/SlopeRequest.h"

struct FSmoothSlopePlanner
{
	static FBuildPlan Plan(const FSlopeRequest& Request);
};
