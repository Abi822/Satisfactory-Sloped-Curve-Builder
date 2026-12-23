#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Curve/CurveRequest.h"

struct FSideLayout;
struct FSideViewGap;

struct FCurvePlanner
{
	static FBuildPlan Plan(const FCurveRequest &Request);
	static FTransform StartPiece(const FCurveRequest &Request);

private:
	static FSideViewGap BendGap(const FCurveRequest &Request);
	static double OuterEdgeHeight(const FCurveRequest &Request);
	static TArray<FTransform> PlaceLane(const FCurveRequest &Request, FSideLayout Layout, double StraightHeight);
	static FTransform TurnedIntoPlace(const FTransform &Transform, const FCurveRequest &Request);
	static FTransform MirroredAcrossLevelAt(const FTransform &Transform, double MirrorHeight);
};
