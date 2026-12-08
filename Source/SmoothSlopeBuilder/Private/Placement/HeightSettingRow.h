#pragma once

#include "CoreMinimal.h"
#include "Placement/SettingRow.h"

struct FHeightSettingRow
{
	static FSettingRow Make(double EndDrop, const FText& Keys);
	static FSettingRow MakeSideways(double EndDrop, bool bTurnsRight, const FText& Keys);
	static FSettingRow MakeArchSpan(double Span, const FText& Keys);
	static FSettingRow MakeArchHeight(double Height, const FText& Keys);
};
