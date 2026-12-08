#include "Placement/FacingSettingRow.h"

#include "Config/BuilderConfig.h"

FSettingRow FFacingSettingRow::Make(EFacing Facing)
{
	return FSettingRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Facing", "Facing: {0}"), NameOf(Facing)),
		FBuilderConfig::FlipKey().GetDisplayName()};
}

FText FFacingSettingRow::NameOf(EFacing Facing)
{
	switch (Facing)
	{
	case EFacing::Side:
		return NSLOCTEXT("SmoothSlopeBuilder", "Setting.FacingSide", "Side");
	default:
		return NSLOCTEXT("SmoothSlopeBuilder", "Setting.FacingDown", "Down");
	}
}
