#pragma once

#include "CoreMinimal.h"
#include "Config/BuilderConfigSection.h"

enum class EBuilderConfigType : uint8
{
	Key,
	Toggle,
	Number,
};

struct FBuilderConfigEntry
{
	FBuilderConfigSection Section;
	const TCHAR *Name;
	EBuilderConfigType Type;
	FText DisplayName;
	FText Tooltip;
	FString DefaultKey;
	bool bDefaultToggle = false;
	float DefaultNumber = 0.0f;
	float LowestNumber = 0.0f;
	float HighestNumber = 0.0f;
};
