#pragma once

#include "CoreMinimal.h"
#include "BuildModes/BuildKind.h"

class FBuildPiece;

class FBuilderSettings
{
public:
	static FBuilderSettings& Local();
	static FText NameOf(EBuildKind Shape);
	static bool UsesBendSize(EBuildKind Shape);
	static bool UsesPlacement(EBuildKind Shape);
	static bool UsesFlip(EBuildKind Shape) { return Shape == EBuildKind::CCurve; }

	EBuildKind ShapeFor(const FBuildPiece& Piece) const;
	int32 GetWidth() const { return Width; }
	int32 GetBendSize() const { return BendSize; }
	bool IsHorizontal(EBuildKind Shape) const { return HorizontalShapes.Contains(Shape); }
	bool IsFlipped(EBuildKind Shape) const { return FlippedShapes.Contains(Shape); }

	void NextShape(const FBuildPiece& Piece);
	void ChangeWidth(int32 Delta);
	void ChangeBendSize(int32 Delta);
	void TogglePlacement(EBuildKind Shape);
	void ToggleFlip(EBuildKind Shape);

private:
	EBuildKind ChosenShape = EBuildKind::SmoothSlope;
	int32 Width = 1;
	int32 BendSize = 2;
	TSet<EBuildKind> HorizontalShapes;
	TSet<EBuildKind> FlippedShapes;
};
