#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Geometry/BridgeRequest.h"
#include "Geometry/SlopePlan.h"

struct FSidePose;
struct FSideViewGap;

struct FSmoothBridgePlanner
{
	static FSlopePlan Plan(const FBridgeRequest& Request);

private:
	static FSlopePlan PlanOverGap(const FBridgeRequest& Request);
	static FSlopePlan PlanSideBend(const FBridgeRequest& Request);
	static FSlopePlan LayAcross(const FSideViewGap& Gap, TFunctionRef<FTransform(const FSidePose&)> PlacePose);
};
