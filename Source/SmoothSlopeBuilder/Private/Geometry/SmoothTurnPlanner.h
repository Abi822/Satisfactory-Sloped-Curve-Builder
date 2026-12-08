#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopePlan.h"
#include "Geometry/TurnRequest.h"

struct FSmoothTurnPlanner
{
	static FSlopePlan Plan(const FTurnRequest& Request);
};
