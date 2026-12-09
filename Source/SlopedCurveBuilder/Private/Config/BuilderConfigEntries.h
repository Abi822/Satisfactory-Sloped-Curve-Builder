#pragma once

#include "CoreMinimal.h"
#include "Config/BuilderConfigEntry.h"

struct FBuilderConfigEntries
{
	static const FBuilderConfigEntry &ShapeKey();
	static const FBuilderConfigEntry &WiderKey();
	static const FBuilderConfigEntry &NarrowerKey();
	static const FBuilderConfigEntry &BendKey();
	static const FBuilderConfigEntry &PlacementKey();
	static const FBuilderConfigEntry &SideKey();
	static const FBuilderConfigEntry &FlipKey();
	static const FBuilderConfigEntry &MaxSlopeTilt();
	static const FBuilderConfigEntry &PairHalfFoundations();
	static const FBuilderConfigEntry &ShowBehindWalls();
	static const FBuilderConfigEntry &BehindWallsOpacity();
	static const FBuilderConfigEntry &ShowKeyPanel();
	static const FBuilderConfigEntry &KeyPanelSize();
	static const FBuilderConfigEntry &KeyPanelTop();

	static TArray<const FBuilderConfigEntry *> All();
	static FText SectionName(const TCHAR *Section);
};
