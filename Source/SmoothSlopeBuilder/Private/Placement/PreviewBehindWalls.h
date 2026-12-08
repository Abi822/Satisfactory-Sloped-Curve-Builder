#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;

struct FPreviewBehindWalls
{
	static void ShowOn(AActor& Hologram);
	static void RemoveFrom(AActor& Hologram);

private:
	static UMaterialInstanceDynamic* Material();
};
