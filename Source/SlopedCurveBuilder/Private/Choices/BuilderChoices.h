#pragma once

#include "CoreMinimal.h"
#include "Choices/BuildShape.h"

class FBuildPiece;

class FBuilderChoices
{
public:
	static FBuilderChoices &Local();
	static FText NameOf(EBuildShape Shape);
	static bool IsCurve(EBuildShape Shape) { return Shape == EBuildShape::JCurve || Shape == EBuildShape::CCurve; }
	static bool CanFlip(EBuildShape Shape) { return Shape == EBuildShape::CCurve; }
	static bool HasPlacement(EBuildShape Shape) { return IsCurve(Shape) || Shape == EBuildShape::SmoothBridge; }
	static bool HasBend(EBuildShape Shape) { return IsCurve(Shape) || Shape == EBuildShape::SmoothBridge; }

	EBuildShape ShapeFor(const FBuildPiece &Piece) const;
	int32 GetWidth() const { return Width; }
	int32 GetCurveBendSize() const { return CurveBendSize; }
	int32 GetBridgeMiddleLift() const { return BridgeMiddleLift; }
	bool IsHorizontal(EBuildShape Shape) const { return HorizontalShapes.Contains(Shape); }
	bool IsFlipped(EBuildShape Shape) const { return FlippedShapes.Contains(Shape); }
	bool IsOnItsSide(EBuildShape Shape) const { return OnItsSideShapes.Contains(Shape); }

	void NextShape(const FBuildPiece &Piece);
	void ChangeWidth(int32 Delta);
	void ChangeBend(EBuildShape Shape, int32 Delta);
	void LimitBridgeMiddleLift(int32 MaxSteps);
	void TogglePlacement(EBuildShape Shape);
	void ToggleFlip(EBuildShape Shape);
	void ToggleOnItsSide(EBuildShape Shape);

private:
	static void Toggle(TSet<EBuildShape> &Shapes, EBuildShape Shape);

	EBuildShape ChosenShape = EBuildShape::SmoothSlope;
	int32 Width = 1;
	int32 CurveBendSize = 1;
	int32 BridgeMiddleLift = 0;
	TSet<EBuildShape> HorizontalShapes = {EBuildShape::SmoothBridge};
	TSet<EBuildShape> FlippedShapes;
	TSet<EBuildShape> OnItsSideShapes;
};
