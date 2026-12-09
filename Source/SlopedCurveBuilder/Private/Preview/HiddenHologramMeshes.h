#pragma once

#include "CoreMinimal.h"

class AFGHologram;
class UStaticMeshComponent;

class FHiddenHologramMeshes
{
public:
	void Hide(AFGHologram &Hologram);
	void Restore();

private:
	TArray<TWeakObjectPtr<UStaticMeshComponent>> HiddenMeshes;
};
