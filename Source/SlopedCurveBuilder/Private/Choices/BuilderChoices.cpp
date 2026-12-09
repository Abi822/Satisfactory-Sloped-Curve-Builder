#include "Choices/BuilderChoices.h"
#include "Algo/Find.h"
#include "Geometry/Common/BuildLimits.h"
#include "Pieces/BuildPiece.h"

namespace BuilderShapes
{
	const EBuildShape InCycleOrder[] = {
		EBuildShape::SmoothSlope,
		EBuildShape::JCurve,
		EBuildShape::CCurve,
		EBuildShape::SmoothTurn,
		EBuildShape::SmoothBridge,
	};
}

FBuilderChoices &FBuilderChoices::Local()
{
	static FBuilderChoices Choices;
	return Choices;
}

FText FBuilderChoices::NameOf(EBuildShape Shape)
{
	switch (Shape)
	{
	case EBuildShape::SmoothSlope:
		return NSLOCTEXT("SlopedCurveBuilder", "Shape.Slope", "Slope");
	case EBuildShape::JCurve:
		return NSLOCTEXT("SlopedCurveBuilder", "Shape.JCurve", "J Curve");
	case EBuildShape::CCurve:
		return NSLOCTEXT("SlopedCurveBuilder", "Shape.CCurve", "C Curve");
	case EBuildShape::SmoothTurn:
		return NSLOCTEXT("SlopedCurveBuilder", "Shape.Turn", "Turn");
	case EBuildShape::SmoothBridge:
		return NSLOCTEXT("SlopedCurveBuilder", "Shape.Bridge", "Bridge");
	default:
		return FText::GetEmpty();
	}
}

EBuildShape FBuilderChoices::ShapeFor(const FBuildPiece &Piece) const
{
	if (Piece.SupportsShape(ChosenShape))
	{
		return ChosenShape;
	}
	const EBuildShape *FirstSupported = Algo::FindByPredicate(BuilderShapes::InCycleOrder,
															  [&Piece](EBuildShape Candidate)
															  { return Piece.SupportsShape(Candidate); });
	return FirstSupported ? *FirstSupported : EBuildShape::SmoothSlope;
}

void FBuilderChoices::NextShape(const FBuildPiece &Piece)
{
	const TArrayView<const EBuildShape> Cycle(BuilderShapes::InCycleOrder);
	const int32 CurrentIndex = FMath::Max(Cycle.IndexOfByKey(ShapeFor(Piece)), 0);
	for (int32 Step = 1; Step <= Cycle.Num(); ++Step)
	{
		const EBuildShape Candidate = Cycle[(CurrentIndex + Step) % Cycle.Num()];
		if (Piece.SupportsShape(Candidate))
		{
			ChosenShape = Candidate;
			return;
		}
	}
}

void FBuilderChoices::TogglePlacement(EBuildShape Shape)
{
	Toggle(HorizontalShapes, Shape);
}

void FBuilderChoices::ToggleFlip(EBuildShape Shape)
{
	Toggle(FlippedShapes, Shape);
}

void FBuilderChoices::ToggleOnItsSide(EBuildShape Shape)
{
	Toggle(OnItsSideShapes, Shape);
}

void FBuilderChoices::Toggle(TSet<EBuildShape> &Shapes, EBuildShape Shape)
{
	if (Shapes.Remove(Shape) == 0)
	{
		Shapes.Add(Shape);
	}
}

void FBuilderChoices::ChangeWidth(int32 Delta)
{
	Width = FMath::Clamp(Width + Delta, 1, FBuildLimits::MaxLaneCount);
}

void FBuilderChoices::ChangeBend(EBuildShape Shape, int32 Delta)
{
	if (Shape == EBuildShape::SmoothBridge)
	{
		BridgeMiddleLift = FMath::Clamp(BridgeMiddleLift + Delta, -FBuildLimits::MaxBridgeMiddleLiftSteps, FBuildLimits::MaxBridgeMiddleLiftSteps);
		return;
	}
	CurveBendSize = FMath::Clamp(CurveBendSize + Delta, 1, FBuildLimits::MaxBendInPieces);
}

void FBuilderChoices::LimitBridgeMiddleLift(int32 MaxSteps)
{
	BridgeMiddleLift = FMath::Clamp(BridgeMiddleLift, -MaxSteps, MaxSteps);
}
