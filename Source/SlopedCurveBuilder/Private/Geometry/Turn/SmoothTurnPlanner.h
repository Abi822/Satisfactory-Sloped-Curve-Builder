#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Turn/TurnRequest.h"

struct FTurnGap;

struct FSmoothTurnPlanner
{
	static FBuildPlan Plan(const FTurnRequest &Request);

private:
	static FTurnGap GapFor(const FTurnRequest &Request, int32 TurnSize, TConstArrayView<double> InwardOffsets);
};
