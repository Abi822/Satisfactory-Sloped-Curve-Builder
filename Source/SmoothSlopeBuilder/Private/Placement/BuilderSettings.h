#pragma once

#include "CoreMinimal.h"
#include "BuildModes/BuildKind.h"

class FBuilderSettings
{
public:
	static FBuilderSettings& Local();
	static FText NameOf(EBuildKind Shape);
	static bool UsesBendSize(EBuildKind Shape);

	EBuildKind GetShape() const { return Shape; }
	int32 GetWidth() const { return Width; }
	int32 GetBendSize() const { return BendSize; }

	void NextShape();
	void ChangeWidth(int32 Delta);
	void ChangeBendSize(int32 Delta);

private:
	EBuildKind Shape = EBuildKind::SmoothSlope;
	int32 Width = 1;
	int32 BendSize = 2;
};
