#include "KeyPanel/KeyPanelRows.h"

#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"

FKeyPanelRow FKeyPanelRows::Shape(EBuildShape Shape)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Shape", "Shape: {0}"), FBuilderChoices::NameOf(Shape)),
		FBuilderConfig::ShapeKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Lanes(int32 LaneCount, bool bStacksUpward)
{
	const FText Label = bStacksUpward
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.Rows", "Height: {0} {0}|plural(one=row,other=rows)")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.Width", "Width: {0}");
	return FKeyPanelRow{
		FText::Format(Label, LaneCount),
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.WidthKeys", "{0} / {1}"),
			FBuilderConfig::WiderKey().GetDisplayName(), FBuilderConfig::NarrowerKey().GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::Placement(bool bIsHorizontal)
{
	const FText PlacementName = bIsHorizontal
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.Horizontal", "Horizontal")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.Vertical", "Vertical");
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Placement", "Placement: {0}"), PlacementName),
		FBuilderConfig::PlacementKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Facing(bool bFormsArch)
{
	const FText FacingName = bFormsArch
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.FacingDown", "Down")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.FacingSide", "Side");
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Facing", "Facing: {0}"), FacingName),
		FBuilderConfig::FlipKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Bend(double Metres)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Bend", "Bend: {0} m"), FText::AsNumber(Metres)),
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.BendKeys", "{0} + Scroll"), FBuilderConfig::BendKey().GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::SlopeHeight(double EndDrop)
{
	return FKeyPanelRow{
		HeightLabel(EndDrop),
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.SlopeHeightKeys", "Scroll / Hold {0}"), EKeys::LeftControl.GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::SlopeHeightFromRamp()
{
	return FKeyPanelRow{
		NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightFromRamp", "Height: from the ramp"),
		NSLOCTEXT("SmoothSlopeBuilder", "Setting.RampKeys", "Aim at a ramp")};
}

FKeyPanelRow FKeyPanelRows::CurveHeight(double EndDrop)
{
	return FKeyPanelRow{HeightLabel(EndDrop), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::CurveSideways(double EndDrop, bool bTurnsRight)
{
	const FText Label = bTurnsRight
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.SideRight", "Side: {0} m right")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.SideLeft", "Side: {0} m left");
	return FKeyPanelRow{FText::Format(Label, WholeMetres(EndDrop)), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::ArchSpan(double Span)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchSpan", "Span: {0} m"), WholeMetres(Span)),
		NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchSpanKeys", "Aim")};
}

FKeyPanelRow FKeyPanelRows::ArchHeight(double Height)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchHeight", "Height: {0} m"), WholeMetres(Height)),
		AimOrScroll()};
}

FText FKeyPanelRows::HeightLabel(double EndDrop)
{
	if (FMath::Abs(EndDrop) < 50.0)
	{
		return NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightLevel", "Height: level");
	}
	const FText Label = EndDrop < 0.0
		? NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightUp", "Height: {0} m up")
		: NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightDown", "Height: {0} m down");
	return FText::Format(Label, WholeMetres(EndDrop));
}

FText FKeyPanelRows::WholeMetres(double Distance)
{
	const FNumberFormattingOptions NoFraction = FNumberFormattingOptions().SetMaximumFractionalDigits(0);
	return FText::AsNumber(FMath::Abs(Distance) / 100.0, &NoFraction);
}

FText FKeyPanelRows::AimOrScroll()
{
	return NSLOCTEXT("SmoothSlopeBuilder", "Setting.JCurveHeightKeys", "Aim / Scroll");
}
