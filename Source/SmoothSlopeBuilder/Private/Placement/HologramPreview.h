#pragma once

#include "CoreMinimal.h"

class AFGBuildableHologram;
class AFGHologram;
class UStaticMeshComponent;

struct FHologramPreview
{
	static void Show(AFGBuildableHologram& Hologram, TConstArrayView<FTransform> WorldTransforms);
	static void Clear(AFGBuildableHologram& Hologram);
};

class FHiddenHologramMeshes
{
public:
	void Hide(AFGHologram& Hologram);
	void Restore();

private:
	TArray<TWeakObjectPtr<UStaticMeshComponent>> HiddenMeshes;
};
