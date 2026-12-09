#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Common/BuildPlan.h"
#include "Templates/Function.h"

struct FBridgeStretch;
struct FSidePose;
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
	static FBridgeStretch LeavingFlat(const FBridgeRequest &Request);
	static FBridgeStretch LeavingVertically(const FBridgeRequest &Request, bool bLeavesUpward);
	static FBridgeStretch Arching(const FBridgeRequest &Request);
	static FSideViewGap GapFrom(const FBridgeRequest &Request, const FVector &Origin);
	static bool SpanFits(const FSideViewGap &Gap);
	static FBuildPlan LayStretch(const FBridgeRequest &Request, const FBridgeStretch &Stretch);
	static FBuildPlan PlanSideBend(const FBridgeRequest &Request);
	static TOptional<FSideShape> PlainShapeOver(const FSideViewGap &Gap);
	static FBuildPlan LayShape(const FSideViewGap &Gap, const FSideShape &Shape, TFunctionRef<FTransform(const FSidePose &)> PlacePose);
};
