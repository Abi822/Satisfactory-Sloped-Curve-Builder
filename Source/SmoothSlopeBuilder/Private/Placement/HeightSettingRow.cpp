#include "Placement/HeightSettingRow.h"

namespace HeightSettingText
{
	FText WholeMetres(double Distance)
	{
		const FNumberFormattingOptions NoFraction = FNumberFormattingOptions().SetMaximumFractionalDigits(0);
		return FText::AsNumber(FMath::Abs(Distance) / 100.0, &NoFraction);
	}
}

FSettingRow FHeightSettingRow::Make(double EndDrop, const FText& Keys)
{
	const FText Metres = HeightSettingText::WholeMetres(EndDrop);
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

FSettingRow FHeightSettingRow::MakeSideways(double EndDrop, bool bTurnsRight, const FText& Keys)
{
	const FText Label = bTurnsRight
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.SideRight", "Side: {0} m right")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.SideLeft", "Side: {0} m left");
	return FSettingRow{FText::Format(Label, HeightSettingText::WholeMetres(EndDrop)), Keys};
}

FSettingRow FHeightSettingRow::MakeArchSpan(double Span, const FText& Keys)
{
	return FSettingRow{FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchSpan", "Span: {0} m"), HeightSettingText::WholeMetres(Span)), Keys};
}

FSettingRow FHeightSettingRow::MakeArchHeight(double Height, const FText& Keys)
{
	return FSettingRow{FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchHeight", "Height: {0} m"), HeightSettingText::WholeMetres(Height)), Keys};
}
