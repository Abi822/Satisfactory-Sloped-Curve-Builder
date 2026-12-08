#include "Placement/HeightSettingRow.h"

FSettingRow FHeightSettingRow::Make(double EndDrop, const FText& Keys)
{
	const FNumberFormattingOptions WholeMetres = FNumberFormattingOptions().SetMaximumFractionalDigits(0);
	const FText Metres = FText::AsNumber(FMath::Abs(EndDrop) / 100.0, &WholeMetres);
	FText Label;
	if (FMath::Abs(EndDrop) < 50.0)
	{
		Label = NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightLevel", "Height: level");
	}
	else if (EndDrop < 0.0)
	{
		Label = FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightUp", "Height: {0} m up"), Metres);
	}
	else
	{
		Label = FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightDown", "Height: {0} m down"), Metres);
	}
	return FSettingRow{Label, Keys};
}
