#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Common/BuildPlan.h"
#include "Templates/Function.h"

struct FSidePose;
struct FSideViewGap;

struct FSmoothBridgePlanner
{
	static FBuildPlan Plan(const FBridgeRequest& Request);

private:
	static FBuildPlan PlanOverGap(const FBridgeRequest& Request);
	static FBuildPlan PlanSideBend(const FBridgeRequest& Request);
	static FBuildPlan LayAcross(const FSideViewGap& Gap, TFunctionRef<FTransform(const FSidePose&)> PlacePose);
};
