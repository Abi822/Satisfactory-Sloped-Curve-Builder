#pragma once

#include "CoreMinimal.h"
#include "Choices/BuildShape.h"

class FBuildPiece;

class FBuilderChoices
{
public:
	static FBuilderChoices& Local();
	static FText NameOf(EBuildShape Shape);
	static bool IsCurve(EBuildShape Shape) { return Shape == EBuildShape::JCurve || Shape == EBuildShape::CCurve; }
	static bool CanFlip(EBuildShape Shape) { return Shape == EBuildShape::CCurve; }

	EBuildShape ShapeFor(const FBuildPiece& Piece) const;
	int32 GetWidth() const { return Width; }
	int32 GetBendSize() const { return BendSize; }
	bool IsHorizontal(EBuildShape Shape) const { return HorizontalShapes.Contains(Shape); }
	bool IsFlipped(EBuildShape Shape) const { return FlippedShapes.Contains(Shape); }

	void NextShape(const FBuildPiece& Piece);
	void ChangeWidth(int32 Delta);
	void ChangeBendSize(int32 Delta);
	void TogglePlacement(EBuildShape Shape);
	void ToggleFlip(EBuildShape Shape);

private:
	static void Toggle(TSet<EBuildShape>& Shapes, EBuildShape Shape);

	EBuildShape ChosenShape = EBuildShape::SmoothSlope;
	int32 Width = 1;
	int32 BendSize = 2;
	TSet<EBuildShape> HorizontalShapes;
	TSet<EBuildShape> FlippedShapes;
};
