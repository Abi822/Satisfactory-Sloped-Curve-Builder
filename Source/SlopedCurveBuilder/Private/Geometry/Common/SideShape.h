#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Common/SideProfile.h"

struct FSideShape
{
	TArray<double> Tilts;
	double VisibleLength = 0.0;
	FShapeSummary Summary;

	double DropAt(double Along) const;
	double LargestStep(const FSideViewGap &Gap) const;
	double SteepestTilt() const;
	double FirstStep(const FSideViewGap &Gap) const;
	FSideLayout LayOver(const FSideViewGap &Gap) const;
};
