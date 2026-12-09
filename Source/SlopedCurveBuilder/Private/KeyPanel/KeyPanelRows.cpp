#include "KeyPanel/KeyPanelRows.h"
#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"

FKeyPanelRow FKeyPanelRows::Shape(EBuildShape Shape)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.Shape", "Shape: {0}"), FBuilderChoices::NameOf(Shape)),
		FBuilderConfig::ShapeKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Lanes(int32 LaneCount, bool bStacksUpward)
{
	const FText Label = bStacksUpward
							? NSLOCTEXT("SlopedCurveBuilder", "Setting.Rows", "Height: {0} {0}|plural(one=row,other=rows)")
							: NSLOCTEXT("SlopedCurveBuilder", "Setting.Width", "Width: {0}");
	return FKeyPanelRow{
		FText::Format(Label, LaneCount),
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.WidthKeys", "{0} / {1}"),
					  FBuilderConfig::WiderKey().GetDisplayName(), FBuilderConfig::NarrowerKey().GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::Placement(bool bIsHorizontal)
{
	const FText PlacementName = bIsHorizontal
									? NSLOCTEXT("SlopedCurveBuilder", "Setting.Horizontal", "Horizontal")
									: NSLOCTEXT("SlopedCurveBuilder", "Setting.Vertical", "Vertical");
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.Placement", "Placement: {0}"), PlacementName),
		FBuilderConfig::PlacementKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Facing(bool bFormsArch)
{
	const FText FacingName = bFormsArch
								 ? NSLOCTEXT("SlopedCurveBuilder", "Setting.FacingDown", "Down")
								 : NSLOCTEXT("SlopedCurveBuilder", "Setting.FacingSide", "Side");
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.Facing", "Facing: {0}"), FacingName),
		FBuilderConfig::FlipKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Side(bool bOnItsSide)
{
	const FText SideName = bOnItsSide
							   ? NSLOCTEXT("SlopedCurveBuilder", "Setting.OnItsSide", "On its side")
							   : NSLOCTEXT("SlopedCurveBuilder", "Setting.Upright", "Upright");
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.Side", "Piece: {0}"), SideName),
		FBuilderConfig::SideKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Bend(double Metres)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.Bend", "Bend: {0} m"), FText::AsNumber(Metres)),
		BendKeys()};
}

FKeyPanelRow FKeyPanelRows::BridgeBend(double MiddleLift)
{
	if (FMath::Abs(MiddleLift) < 50.0)
	{
		return FKeyPanelRow{NSLOCTEXT("SlopedCurveBuilder", "Setting.BendAuto", "Bend: auto"), BendKeys()};
	}
	const FText Label = MiddleLift > 0.0
							? NSLOCTEXT("SlopedCurveBuilder", "Setting.BendUp", "Bend: {0} m up")
							: NSLOCTEXT("SlopedCurveBuilder", "Setting.BendDown", "Bend: {0} m down");
	return FKeyPanelRow{FText::Format(Label, WholeMetres(MiddleLift)), BendKeys()};
}

FText FKeyPanelRows::BendKeys()
{
	return FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.BendKeys", "{0} + Scroll"), FBuilderConfig::BendKey().GetDisplayName());
}

FKeyPanelRow FKeyPanelRows::SlopeHeight(double EndDrop)
{
	return FKeyPanelRow{
		HeightLabel(EndDrop),
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.SlopeHeightKeys", "Scroll / Hold {0}"), EKeys::LeftControl.GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::SlopeHeightFromRamp()
{
	return FKeyPanelRow{
		NSLOCTEXT("SlopedCurveBuilder", "Setting.HeightFromRamp", "Height: from the ramp"),
		NSLOCTEXT("SlopedCurveBuilder", "Setting.RampKeys", "Aim at a ramp")};
}

FKeyPanelRow FKeyPanelRows::CurveHeight(double EndDrop)
{
	return FKeyPanelRow{HeightLabel(EndDrop), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::CurveSideways(double EndDrop, bool bTurnsRight)
{
	const FText Label = bTurnsRight
							? NSLOCTEXT("SlopedCurveBuilder", "Setting.SideRight", "Side: {0} m right")
							: NSLOCTEXT("SlopedCurveBuilder", "Setting.SideLeft", "Side: {0} m left");
	return FKeyPanelRow{FText::Format(Label, WholeMetres(EndDrop)), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::ArchSpan(double Span)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.ArchSpan", "Span: {0} m"), WholeMetres(Span)),
		NSLOCTEXT("SlopedCurveBuilder", "Setting.ArchSpanKeys", "Aim")};
}

FKeyPanelRow FKeyPanelRows::ArchHeight(double Height)
{
	return FKeyPanelRow{
		FText::Format(NSLOCTEXT("SlopedCurveBuilder", "Setting.ArchHeight", "Height: {0} m"), WholeMetres(Height)),
		AimOrScroll()};
}

FText FKeyPanelRows::HeightLabel(double EndDrop)
{
	if (FMath::Abs(EndDrop) < 50.0)
	{
		return NSLOCTEXT("SlopedCurveBuilder", "Setting.HeightLevel", "Height: level");
	}
	const FText Label = EndDrop < 0.0
							? NSLOCTEXT("SlopedCurveBuilder", "Setting.HeightUp", "Height: {0} m up")
							: NSLOCTEXT("SlopedCurveBuilder", "Setting.HeightDown", "Height: {0} m down");
	return FText::Format(Label, WholeMetres(EndDrop));
}

FText FKeyPanelRows::WholeMetres(double Distance)
{
	const FNumberFormattingOptions NoFraction = FNumberFormattingOptions().SetMaximumFractionalDigits(0);
	return FText::AsNumber(FMath::Abs(Distance) / 100.0, &NoFraction);
}

FText FKeyPanelRows::AimOrScroll()
{
	return NSLOCTEXT("SlopedCurveBuilder", "Setting.JCurveHeightKeys", "Aim / Scroll");
}
