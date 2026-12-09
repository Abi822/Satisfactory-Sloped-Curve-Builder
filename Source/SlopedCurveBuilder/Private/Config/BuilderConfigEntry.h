#pragma once

#include "CoreMinimal.h"

enum class EBuilderConfigType : uint8
{
	Key,
	Toggle,
	Number,
};

struct FBuilderConfigEntry
{
	const TCHAR* Section;
	const TCHAR* Name;
	EBuilderConfigType Type;
	FText DisplayName;
	FText Tooltip;
	FString DefaultKey;
	bool bDefaultToggle = false;
	float DefaultNumber = 0.0f;
	float LowestNumber = 0.0f;
	float HighestNumber = 0.0f;
};
