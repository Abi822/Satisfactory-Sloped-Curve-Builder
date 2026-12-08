#pragma once

#include "CoreMinimal.h"
#include "Placement/SettingRow.h"

struct FHeightSettingRow
{
	static FSettingRow Make(double EndDrop, const FText& Keys);
};
