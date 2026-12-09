#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGHologramBuildModeDescriptor.h"
#include "SlopeCurveBuildMode.generated.h"

class AFGHologram;

UCLASS()
class USlopeCurveBuildMode : public UFGHologramBuildModeDescriptor
{
	GENERATED_BODY()

public:
	USlopeCurveBuildMode();

	static bool IsActiveOn(const AFGHologram &Hologram);
};
