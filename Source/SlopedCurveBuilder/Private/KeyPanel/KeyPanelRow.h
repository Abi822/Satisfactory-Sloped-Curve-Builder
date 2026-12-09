#pragma once

#include "CoreMinimal.h"

struct FKeyPanelRow
{
	FText Label;
	FText Keys;

	bool operator==(const FKeyPanelRow &Other) const
	{
		return Label.EqualTo(Other.Label) && Keys.EqualTo(Other.Keys);
	}
};
