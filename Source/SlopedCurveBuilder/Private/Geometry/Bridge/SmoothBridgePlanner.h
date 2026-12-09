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
	static FBuildPlan PlanLane(const FBridgeRequest& Request);
	static FBuildPlan PlanConcentricLanes(const FBridgeRequest& Request, FBuildPlan PlacedLane);
	static FBuildPlan PlanOverGap(const FBridgeRequest& Request);
	static FBuildPlan PlanThroughLiftedMiddle(const FBridgeRequest& Request);
	static FBuildPlan PlanOneStretch(const FBridgeRequest& Request);
	static FBuildPlan PlanLeavingVertically(const FBridgeRequest& Request);
	static FSideViewGap GapFrom(const FBridgeRequest& Request, const FVector& Origin);
	static FBuildPlan LayOverGap(const FBridgeRequest& Request, const FVector& Origin, const FSideViewGap& Gap);
	static FBuildPlan PlanSideBend(const FBridgeRequest& Request);
	static FBuildPlan LayAcross(const FSideViewGap& Gap, TFunctionRef<FTransform(const FSidePose&)> PlacePose);
};
