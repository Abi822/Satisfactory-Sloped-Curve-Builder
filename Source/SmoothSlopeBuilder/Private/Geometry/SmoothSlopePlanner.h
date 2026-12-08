#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopePlan.h"
#include "Geometry/SlopeRequest.h"

struct FSmoothSlopePlanner
{
	static FSlopePlan Plan(const FSlopeRequest& Request);
};
