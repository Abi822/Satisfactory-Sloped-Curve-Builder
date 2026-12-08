#include "Placement/BuilderSettings.h"

#include "Geometry/SlopeLimits.h"
#include "Placement/BuildPiece.h"

namespace BuilderShapes
{
	const EBuildKind InCycleOrder[] = {
		EBuildKind::SmoothSlope,
		EBuildKind::JCurve,
		EBuildKind::CCurve,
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
	case EBuildKind::CCurve:
		return NSLOCTEXT("SmoothSlopeBuilder", "Shape.CCurve", "C Curve");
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
	return Shape == EBuildKind::JCurve || Shape == EBuildKind::CCurve;
}

bool FBuilderSettings::UsesPlacement(EBuildKind Shape)
{
	return UsesBendSize(Shape);
}

EBuildKind FBuilderSettings::ShapeFor(const FBuildPiece& Piece) const
{
	return Piece.SupportsShape(ChosenShape) ? ChosenShape : EBuildKind::SmoothSlope;
}

void FBuilderSettings::NextShape(const FBuildPiece& Piece)
{
	const int32 ShapeCount = UE_ARRAY_COUNT(BuilderShapes::InCycleOrder);
	const EBuildKind Current = ShapeFor(Piece);
	int32 CurrentIndex = 0;
	for (int32 Index = 0; Index < ShapeCount; ++Index)
	{
		if (BuilderShapes::InCycleOrder[Index] == Current)
		{
			CurrentIndex = Index;
		}
	}
	for (int32 Step = 1; Step <= ShapeCount; ++Step)
	{
		const EBuildKind Candidate = BuilderShapes::InCycleOrder[(CurrentIndex + Step) % ShapeCount];
		if (Piece.SupportsShape(Candidate))
		{
			ChosenShape = Candidate;
			return;
		}
	}
}

void FBuilderSettings::TogglePlacement(EBuildKind Shape)
{
	if (HorizontalShapes.Remove(Shape) == 0)
	{
		HorizontalShapes.Add(Shape);
	}
}

void FBuilderSettings::ToggleFlip(EBuildKind Shape)
{
	if (FlippedShapes.Remove(Shape) == 0)
	{
		FlippedShapes.Add(Shape);
	}
}

void FBuilderSettings::ChangeWidth(int32 Delta)
{
	Width = FMath::Clamp(Width + Delta, 1, FSlopeLimits::MaxLaneCount);
}

void FBuilderSettings::ChangeBendSize(int32 Delta)
{
	BendSize = FMath::Clamp(BendSize + Delta, 1, FSlopeLimits::MaxJCurveBendInFoundations);
}
