#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Curve/CurveRequest.h"

struct FCurvePlanner
{
	static FBuildPlan Plan(const FCurveRequest& Request);
	static FTransform StartPiece(const FCurveRequest& Request);

private:
	static FTransform TurnedIntoPlace(const FTransform& Transform, const FCurveRequest& Request);
	static FTransform MirroredAcrossLevelAt(const FTransform& Transform, double MirrorHeight);
};
