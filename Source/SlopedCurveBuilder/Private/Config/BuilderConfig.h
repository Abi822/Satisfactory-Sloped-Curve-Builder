#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

struct FBuilderConfigEntry;
class UConfigProperty;
class UConfigPropertySection;

struct FBuilderConfig
{
	static FKey ShapeKey();
	static FKey WiderKey();
	static FKey NarrowerKey();
	static FKey BendKey();
	static FKey PlacementKey();
	static FKey SideKey();
	static FKey FlipKey();
	static double MaxSlopeTiltDegrees();
	static bool PairsHalfFoundations();
	static bool ShowsPreviewBehindWalls();
	static float PreviewBehindWallsOpacity();
	static bool ShowsKeyPanel();
	static float KeyPanelSize();
	static float KeyPanelTop();

private:
	static const UConfigProperty *Find(const FBuilderConfigEntry &Entry);
	static const UConfigProperty *FindIn(const UConfigPropertySection *Section, const TCHAR *Name);
	static FKey KeyOf(const FBuilderConfigEntry &Entry);
	static bool ToggleOf(const FBuilderConfigEntry &Entry);
	static float NumberOf(const FBuilderConfigEntry &Entry);
};
