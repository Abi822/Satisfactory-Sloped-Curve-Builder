#pragma once

#include "CoreMinimal.h"

class AFGBuildableHologram;

struct FHologramPreview
{
	static void Show(AFGBuildableHologram& Hologram, TConstArrayView<FTransform> WorldTransforms);
	static void Clear(AFGBuildableHologram& Hologram);
};
