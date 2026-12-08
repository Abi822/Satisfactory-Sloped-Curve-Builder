#pragma once

#include "CoreMinimal.h"
#include "Placement/Facing.h"
#include "Placement/SettingRow.h"

struct FFacingSettingRow
{
	static FSettingRow Make(EFacing Facing);

private:
	static FText NameOf(EFacing Facing);
};
