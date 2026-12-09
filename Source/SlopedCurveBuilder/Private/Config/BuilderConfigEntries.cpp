#include "Config/BuilderConfigEntries.h"

namespace BuilderConfigSections
{
	const TCHAR *const Keys = TEXT("Keys");
	const TCHAR *const Building = TEXT("Building");
	const TCHAR *const Preview = TEXT("Preview");
	const TCHAR *const KeyPanel = TEXT("KeyPanel");

	FText KeyTooltip(const TCHAR *Action)
	{
		return FText::Format(
			NSLOCTEXT("SlopedCurveBuilder", "Config.KeyTooltip", "Key that {0}. Use the Unreal key name, like LeftAlt, PageUp, Delete, BackSpace, CapsLock, F or One"),
			FText::FromString(Action));
	}

	FBuilderConfigEntry Key(const TCHAR *Name, FText DisplayName, const TCHAR *Action, const TCHAR *DefaultKey)
	{
		FBuilderConfigEntry Entry{Keys, Name, EBuilderConfigType::Key, MoveTemp(DisplayName), KeyTooltip(Action)};
		Entry.DefaultKey = DefaultKey;
		return Entry;
	}

	FBuilderConfigEntry Toggle(const TCHAR *Section, const TCHAR *Name, FText DisplayName, FText Tooltip, bool bDefault)
	{
		FBuilderConfigEntry Entry{Section, Name, EBuilderConfigType::Toggle, MoveTemp(DisplayName), MoveTemp(Tooltip)};
		Entry.bDefaultToggle = bDefault;
		return Entry;
	}

	FBuilderConfigEntry Number(const TCHAR *Section, const TCHAR *Name, FText DisplayName, FText Tooltip, float Default, float Lowest, float Highest)
	{
		FBuilderConfigEntry Entry{Section, Name, EBuilderConfigType::Number, MoveTemp(DisplayName), MoveTemp(Tooltip)};
		Entry.DefaultNumber = Default;
		Entry.LowestNumber = Lowest;
		Entry.HighestNumber = Highest;
		return Entry;
	}
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShapeKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Shape"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.ShapeKey", "Switch shape"), TEXT("switches between Slope, J Curve, C Curve, Turn and Bridge"), TEXT("LeftAlt"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::WiderKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Wider"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.WiderKey", "Wider"), TEXT("adds a lane or a row"), TEXT("PageUp"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::NarrowerKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Narrower"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.NarrowerKey", "Narrower"), TEXT("removes a lane or a row"), TEXT("PageDown"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::BendKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Bend"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.BendKey", "Bend size (hold and scroll)"), TEXT("you hold while scrolling to change the bend of a J or C Curve"), TEXT("CapsLock"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::PlacementKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Placement"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.PlacementKey", "Placement"), TEXT("switches a J Curve, C Curve or Bridge between Vertical and Horizontal"), TEXT("Delete"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::SideKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Side"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.SideKey", "Piece on its side"), TEXT("turns a wall or window of a J Curve, C Curve or Bridge on its side or back upright"), TEXT("End"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::FlipKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Key(TEXT("Flip"),
																		NSLOCTEXT("SlopedCurveBuilder", "Config.FlipKey", "Facing"), TEXT("flips a Vertical C Curve into an arch"), TEXT("BackSpace"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::MaxSlopeTilt()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Number(BuilderConfigSections::Building, TEXT("MaxSlopeTilt"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.MaxSlopeTilt", "Steepest Slope (degrees)"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.MaxSlopeTiltTip", "How steep the middle of a Slope may get, from 10 to 60 degrees"),
																		   40.0f, 10.0f, 60.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::PairHalfFoundations()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Toggle(BuilderConfigSections::Building, TEXT("PairHalfFoundations"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.PairHalfFoundations", "Pair half foundations"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.PairHalfFoundationsTip", "Turns every second half foundation around so each pair faces each other and looks like one full foundation"),
																		   true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShowBehindWalls()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Toggle(BuilderConfigSections::Preview, TEXT("ShowBehindWalls"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.ShowBehindWalls", "Show preview behind walls"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.ShowBehindWallsTip", "Draws a faint outline of the parts of the preview hidden behind walls and floors"),
																		   true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::BehindWallsOpacity()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Number(BuilderConfigSections::Preview, TEXT("BehindWallsOpacity"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.BehindWallsOpacity", "Outline strength"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.BehindWallsOpacityTip", "How strong the outline behind walls is, from 0.05 to 1"),
																		   0.45f, 0.05f, 1.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShowKeyPanel()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Toggle(BuilderConfigSections::KeyPanel, TEXT("Show"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.ShowKeyPanel", "Show key panel"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.ShowKeyPanelTip", "Shows the shape, settings and keys on the left of the screen while building"),
																		   true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::KeyPanelSize()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Number(BuilderConfigSections::KeyPanel, TEXT("Size"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.KeyPanelSize", "Panel size"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.KeyPanelSizeTip", "Scales the key panel, from 0.5 to 2"),
																		   1.0f, 0.5f, 2.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::KeyPanelTop()
{
	static const FBuilderConfigEntry Entry = BuilderConfigSections::Number(BuilderConfigSections::KeyPanel, TEXT("Top"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.KeyPanelTop", "Panel height on screen"),
																		   NSLOCTEXT("SlopedCurveBuilder", "Config.KeyPanelTopTip", "Distance from the top of the screen to the panel, counted on a 1080 high screen, from 0 to 1000"),
																		   575.0f, 0.0f, 1000.0f);
	return Entry;
}
TArray<const FBuilderConfigEntry *> FBuilderConfigEntries::All()
{
	return {
		&ShapeKey(), &WiderKey(), &NarrowerKey(), &BendKey(), &PlacementKey(), &SideKey(), &FlipKey(),
		&MaxSlopeTilt(), &PairHalfFoundations(),
		&ShowBehindWalls(), &BehindWallsOpacity(),
		&ShowKeyPanel(), &KeyPanelSize(), &KeyPanelTop()};
}

FText FBuilderConfigEntries::SectionName(const TCHAR *Section)
{
	if (FCString::Strcmp(Section, BuilderConfigSections::Keys) == 0)
	{
		return NSLOCTEXT("SlopedCurveBuilder", "Config.Keys", "Keys");
	}
	if (FCString::Strcmp(Section, BuilderConfigSections::Building) == 0)
	{
		return NSLOCTEXT("SlopedCurveBuilder", "Config.Building", "Building");
	}
	if (FCString::Strcmp(Section, BuilderConfigSections::Preview) == 0)
	{
		return NSLOCTEXT("SlopedCurveBuilder", "Config.Preview", "Preview");
	}
	return NSLOCTEXT("SlopedCurveBuilder", "Config.KeyPanel", "Key panel");
}
