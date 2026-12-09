#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Turn/TurnRequest.h"

struct FSmoothTurnPlanner
{
	static FBuildPlan Plan(const FTurnRequest& Request);
};
