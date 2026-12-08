#pragma once

#include "CoreMinimal.h"
#include "Geometry/BridgeRequest.h"
#include "Geometry/SlopePlan.h"

struct FSmoothBridgePlanner
{
	static FSlopePlan Plan(const FBridgeRequest& Request);
};
