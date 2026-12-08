#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGHologramBuildModeDescriptor.h"
#include "SmoothSlopeBuildMode.generated.h"

class AFGHologram;

UCLASS()
class USmoothSlopeBuildMode : public UFGHologramBuildModeDescriptor
{
	GENERATED_BODY()

public:
	USmoothSlopeBuildMode();

	static bool IsActiveOn(const AFGHologram& Hologram);
};
