#include "Placement/PlacementSettingRow.h"

#include "Config/BuilderConfig.h"

FSettingRow FPlacementSettingRow::Make(bool bIsHorizontal)
{
	const FText PlacementName = bIsHorizontal
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.Horizontal", "Horizontal")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.Vertical", "Vertical");
	return FSettingRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Placement", "Placement: {0}"), PlacementName),
		FBuilderConfig::PlacementKey().GetDisplayName()};
}
