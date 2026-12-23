#include "Config/BuilderConfigEntries.h"

#define LOCTEXT_NAMESPACE "SlopedCurveBuilder"

namespace BuilderConfigMaking
{
	FBuilderConfigSection Keys()
	{
		return {TEXT("Keys"), LOCTEXT("Config.Keys", "Keys")};
	}

	FBuilderConfigSection Building()
	{
		return {TEXT("Building"), LOCTEXT("Config.Building", "Building")};
	}

	FBuilderConfigSection Preview()
	{
		return {TEXT("Preview"), LOCTEXT("Config.Preview", "Preview")};
	}

	FBuilderConfigSection KeyPanel()
	{
		return {TEXT("KeyPanel"), LOCTEXT("Config.KeyPanel", "Key panel")};
	}

	FText KeyTooltip(const TCHAR *Action)
	{
		return FText::Format(
			LOCTEXT("Config.KeyTooltip", "Key that {0}. Use the Unreal key name, like LeftAlt, PageUp, Delete, BackSpace, CapsLock, F or One"),
			FText::FromString(Action));
	}

	FBuilderConfigEntry Key(const TCHAR *Name, FText DisplayName, const TCHAR *Action, const TCHAR *DefaultKey)
	{
		FBuilderConfigEntry Entry{Keys(), Name, EBuilderConfigType::Key, MoveTemp(DisplayName), KeyTooltip(Action)};
		Entry.DefaultKey = DefaultKey;
		return Entry;
	}

	FBuilderConfigEntry Toggle(FBuilderConfigSection Section, const TCHAR *Name, FText DisplayName, FText Tooltip, bool bDefault)
	{
		FBuilderConfigEntry Entry{MoveTemp(Section), Name, EBuilderConfigType::Toggle, MoveTemp(DisplayName), MoveTemp(Tooltip)};
		Entry.bDefaultToggle = bDefault;
		return Entry;
	}

	FBuilderConfigEntry Number(FBuilderConfigSection Section, const TCHAR *Name, FText DisplayName, FText Tooltip, float Default, float Lowest, float Highest)
	{
		FBuilderConfigEntry Entry{MoveTemp(Section), Name, EBuilderConfigType::Number, MoveTemp(DisplayName), MoveTemp(Tooltip)};
		Entry.DefaultNumber = Default;
		Entry.LowestNumber = Lowest;
		Entry.HighestNumber = Highest;
		return Entry;
	}
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShapeKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Shape"), LOCTEXT("Config.ShapeKey", "Switch shape"), TEXT("switches between Slope, J Curve, C Curve, Turn and Bridge"), TEXT("LeftAlt"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::WiderKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Wider"), LOCTEXT("Config.WiderKey", "Wider"), TEXT("adds a lane or a row"), TEXT("PageUp"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::NarrowerKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Narrower"), LOCTEXT("Config.NarrowerKey", "Narrower"), TEXT("removes a lane or a row"), TEXT("PageDown"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::BendKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Bend"), LOCTEXT("Config.BendKey", "Bend size (hold and scroll)"), TEXT("you hold while scrolling to change the bend of a J or C Curve"), TEXT("CapsLock"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::PlacementKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Placement"), LOCTEXT("Config.PlacementKey", "Placement"), TEXT("switches a J Curve, C Curve or Bridge between Vertical and Horizontal"), TEXT("Delete"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::SideKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Side"), LOCTEXT("Config.SideKey", "Piece on its side"), TEXT("turns a wall or window of a J Curve, C Curve or Bridge on its side or back upright"), TEXT("End"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::FlipKey()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Key(
		TEXT("Flip"), LOCTEXT("Config.FlipKey", "Facing"), TEXT("flips a Vertical C Curve into an arch"), TEXT("BackSpace"));
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::MaxSlopeTilt()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Number(
		BuilderConfigMaking::Building(), TEXT("MaxSlopeTilt"),
		LOCTEXT("Config.MaxSlopeTilt", "Steepest Slope (degrees)"),
		LOCTEXT("Config.MaxSlopeTiltTip", "How steep the middle of a Slope may get, from 10 to 60 degrees"),
		40.0f, 10.0f, 60.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::PairHalfFoundations()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Toggle(
		BuilderConfigMaking::Building(), TEXT("PairHalfFoundations"),
		LOCTEXT("Config.PairHalfFoundations", "Pair half foundations"),
		LOCTEXT("Config.PairHalfFoundationsTip", "Turns every second half foundation around so each pair faces each other and looks like one full foundation"),
		true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShowBehindWalls()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Toggle(
		BuilderConfigMaking::Preview(), TEXT("ShowBehindWalls"),
		LOCTEXT("Config.ShowBehindWalls", "Show preview behind walls"),
		LOCTEXT("Config.ShowBehindWallsTip", "Draws a faint outline of the parts of the preview hidden behind walls and floors"),
		true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::BehindWallsOpacity()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Number(
		BuilderConfigMaking::Preview(), TEXT("BehindWallsOpacity"),
		LOCTEXT("Config.BehindWallsOpacity", "Outline strength"),
		LOCTEXT("Config.BehindWallsOpacityTip", "How strong the outline behind walls is, from 0.05 to 1"),
		0.45f, 0.05f, 1.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::ShowKeyPanel()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Toggle(
		BuilderConfigMaking::KeyPanel(), TEXT("Show"),
		LOCTEXT("Config.ShowKeyPanel", "Show key panel"),
		LOCTEXT("Config.ShowKeyPanelTip", "Shows the shape, settings and keys on the left of the screen while building"),
		true);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::KeyPanelSize()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Number(
		BuilderConfigMaking::KeyPanel(), TEXT("Size"),
		LOCTEXT("Config.KeyPanelSize", "Panel size"),
		LOCTEXT("Config.KeyPanelSizeTip", "Scales the key panel, from 0.5 to 2"),
		1.0f, 0.5f, 2.0f);
	return Entry;
}

const FBuilderConfigEntry &FBuilderConfigEntries::KeyPanelTop()
{
	static const FBuilderConfigEntry Entry = BuilderConfigMaking::Number(
		BuilderConfigMaking::KeyPanel(), TEXT("Top"),
		LOCTEXT("Config.KeyPanelTop", "Panel height on screen"),
		LOCTEXT("Config.KeyPanelTopTip", "Distance from the top of the screen to the panel, counted on a 1080 high screen, from 0 to 1000"),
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

#undef LOCTEXT_NAMESPACE
