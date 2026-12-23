#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Common/BuildPlan.h"

struct FBridgeStretch;
struct FSideShape;
struct FSideViewGap;

struct FSmoothBridgePlanner
{
	static FBuildPlan Plan(const FBridgeRequest &Request);

private:
	static FBuildPlan PlanLane(const FBridgeRequest &Request);
	static FBuildPlan PlanConcentricLanes(const FBridgeRequest &Request, FBuildPlan PlacedLane);
	static FBuildPlan PlanOverGap(const FBridgeRequest &Request);
	static FBuildPlan PlanArch(const FBridgeRequest &Request);
	static TOptional<FBridgeStretch> PlainStretch(const FBridgeRequest &Request);
	static TOptional<FBridgeStretch> BowedStretch(const FBridgeRequest &Request, const FBridgeStretch &Plain, double MiddleHeight);
	static TOptional<FBridgeStretch> WithPlainShape(FBridgeStretch Stretch);
	static TOptional<FBridgeStretch> WithBowedShape(FBridgeStretch Stretch, double MiddleHeight, int32 FewestPieces);
	static FBridgeStretch StretchFrom(const FBridgeRequest &Request, const FVector &Origin);
	static FBridgeStretch LeavingFlat(const FBridgeRequest &Request);
	static FBridgeStretch LeavingVertically(const FBridgeRequest &Request, bool bLeavesUpward);
	static FBridgeStretch Arching(const FBridgeRequest &Request);
	static FSideViewGap GapFrom(const FBridgeRequest &Request, const FVector &Origin);
	static bool SpanFits(const FSideViewGap &Gap);
	static FBuildPlan PlanStretch(const FBridgeRequest &Request, const TOptional<FBridgeStretch> &Stretch);
	static FBuildPlan PlanSideBend(const FBridgeRequest &Request);
	static FSideViewGap SideBendGap(const FBridgeRequest &Request, double Ahead, double Outward);
	static FBuildPlan PlanOneLane(const FSideShape &Shape, TConstArrayView<FTransform> Lane);
};
