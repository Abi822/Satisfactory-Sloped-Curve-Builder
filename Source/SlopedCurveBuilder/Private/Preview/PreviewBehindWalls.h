#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class AActor;
class UMaterialInstanceDynamic;

struct FPreviewBehindWalls
{
	static void ShowOn(AActor& Hologram);
	static void RemoveFrom(AActor& Hologram);

private:
	static TStrongObjectPtr<UMaterialInstanceDynamic>& LoadedMaterial();
	static UMaterialInstanceDynamic* LoadMaterial();
};
