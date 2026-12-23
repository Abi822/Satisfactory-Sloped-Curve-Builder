#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Slope/SlopeRequest.h"

struct FSideLayout;
struct FSideViewGap;

struct FSmoothSlopePlanner
{
	static FBuildPlan Plan(const FSlopeRequest &Request);

private:
	static FBuildPlan PlanLevelRow(const FSlopeRequest &Request);
	static FBuildPlan PlanSlope(const FSlopeRequest &Request);
	static FSideViewGap GapOver(const FSlopeRequest &Request, double Span);
	static TArray<FTransform> PlaceLane(const FSlopeRequest &Request, FSideLayout Layout);
	static void SpreadLanes(const FSlopeRequest &Request, TConstArrayView<FTransform> PlacedLane, FBuildPlan &OutPlan);
};
