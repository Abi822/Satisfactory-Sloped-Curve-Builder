#pragma once

#include "CoreMinimal.h"

struct FSettingRow
{
	FText Label;
	FText Keys;

	bool operator==(const FSettingRow& Other) const
	{
		return Label.EqualTo(Other.Label) && Keys.EqualTo(Other.Keys);
	}
};
