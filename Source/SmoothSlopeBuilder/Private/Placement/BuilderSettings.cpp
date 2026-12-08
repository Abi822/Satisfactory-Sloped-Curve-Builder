#include "Placement/BuilderSettings.h"

#include "Geometry/SlopeLimits.h"

namespace BuilderShapes
{
	const EBuildKind InCycleOrder[] = {
		EBuildKind::SmoothSlope,
		EBuildKind::JCurve,
		EBuildKind::SmoothTurn,
		EBuildKind::SmoothBridge,
	};
}

FBuilderSettings& FBuilderSettings::Local()
{
	static FBuilderSettings Settings;
	return Settings;
}

FText FBuilderSettings::NameOf(EBuildKind Shape)
{
	switch (Shape)
	{
	case EBuildKind::SmoothSlope:
		return NSLOCTEXT("SmoothSlopeBuilder", "Shape.Slope", "Slope");
	case EBuildKind::JCurve:
		return NSLOCTEXT("SmoothSlopeBuilder", "Shape.JCurve", "J Curve");
	case EBuildKind::SmoothTurn:
		return NSLOCTEXT("SmoothSlopeBuilder", "Shape.Turn", "Turn");
	case EBuildKind::SmoothBridge:
		return NSLOCTEXT("SmoothSlopeBuilder", "Shape.Bridge", "Bridge");
	default:
		return FText::GetEmpty();
	}
}

bool FBuilderSettings::UsesBendSize(EBuildKind Shape)
{
	return Shape == EBuildKind::JCurve;
}

void FBuilderSettings::NextShape()
{
	const int32 ShapeCount = UE_ARRAY_COUNT(BuilderShapes::InCycleOrder);
	int32 Current = 0;
	for (int32 Index = 0; Index < ShapeCount; ++Index)
	{
		if (BuilderShapes::InCycleOrder[Index] == Shape)
		{
			Current = Index;
		}
	}
	Shape = BuilderShapes::InCycleOrder[(Current + 1) % ShapeCount];
}

void FBuilderSettings::ChangeWidth(int32 Delta)
{
	Width = FMath::Clamp(Width + Delta, 1, FSlopeLimits::MaxLaneCount);
}

void FBuilderSettings::ChangeBendSize(int32 Delta)
{
	BendSize = FMath::Clamp(BendSize + Delta, 1, FSlopeLimits::MaxJCurveBendInFoundations);
}
