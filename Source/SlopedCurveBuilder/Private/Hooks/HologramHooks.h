#pragma once

#include "CoreMinimal.h"

struct FHologramHooks
{
	static void Install();

private:
	static void InstallPlacement();
	static void InstallInput();
	static void InstallCost();
	static void InstallConstruction();
};
