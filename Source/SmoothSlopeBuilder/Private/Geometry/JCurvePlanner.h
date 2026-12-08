#pragma once

#include "CoreMinimal.h"
#include "Geometry/JCurveRequest.h"
#include "Geometry/SlopePlan.h"

struct FJCurvePlanner
{
	static FSlopePlan Plan(const FJCurveRequest& Request);
};
