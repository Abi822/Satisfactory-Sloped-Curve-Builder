#include "KeyPanel/KeyPanelRows.h"
#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"

#define LOCTEXT_NAMESPACE "SlopedCurveBuilder"

FKeyPanelRow FKeyPanelRows::Shape(EBuildShape Shape)
{
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.Shape", "Shape: {0}"), FBuilderChoices::NameOf(Shape)),
		FBuilderConfig::ShapeKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Lanes(int32 LaneCount, bool bStacksUpward)
{
	const FText Label = bStacksUpward
							? LOCTEXT("Setting.Rows", "Height: {0} {0}|plural(one=row,other=rows)")
							: LOCTEXT("Setting.Width", "Width: {0}");
	return FKeyPanelRow{
		FText::Format(Label, LaneCount),
		FText::Format(LOCTEXT("Setting.WidthKeys", "{0} / {1}"),
					  FBuilderConfig::WiderKey().GetDisplayName(), FBuilderConfig::NarrowerKey().GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::Placement(bool bIsHorizontal)
{
	const FText PlacementName = bIsHorizontal
									? LOCTEXT("Setting.Horizontal", "Horizontal")
									: LOCTEXT("Setting.Vertical", "Vertical");
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.Placement", "Placement: {0}"), PlacementName),
		FBuilderConfig::PlacementKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Facing(bool bFormsArch)
{
	const FText FacingName = bFormsArch
								 ? LOCTEXT("Setting.FacingDown", "Down")
								 : LOCTEXT("Setting.FacingSide", "Side");
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.Facing", "Facing: {0}"), FacingName),
		FBuilderConfig::FlipKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Side(bool bOnItsSide)
{
	const FText SideName = bOnItsSide
							   ? LOCTEXT("Setting.OnItsSide", "On its side")
							   : LOCTEXT("Setting.Upright", "Upright");
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.Side", "Piece: {0}"), SideName),
		FBuilderConfig::SideKey().GetDisplayName()};
}

FKeyPanelRow FKeyPanelRows::Bend(double Metres)
{
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.Bend", "Bend: {0} m"), FText::AsNumber(Metres)),
		BendKeys()};
}

FKeyPanelRow FKeyPanelRows::BridgeBend(double MiddleLift)
{
	if (IsAboutLevel(MiddleLift))
	{
		return FKeyPanelRow{LOCTEXT("Setting.BendAuto", "Bend: auto"), BendKeys()};
	}
	const FText Label = MiddleLift > 0.0
							? LOCTEXT("Setting.BendUp", "Bend: {0} m up")
							: LOCTEXT("Setting.BendDown", "Bend: {0} m down");
	return FKeyPanelRow{FText::Format(Label, WholeMetres(MiddleLift)), BendKeys()};
}

FText FKeyPanelRows::BendKeys()
{
	return FText::Format(LOCTEXT("Setting.BendKeys", "{0} + Scroll"), FBuilderConfig::BendKey().GetDisplayName());
}

FKeyPanelRow FKeyPanelRows::SlopeHeight(double EndDrop)
{
	return FKeyPanelRow{
		HeightLabel(EndDrop),
		FText::Format(LOCTEXT("Setting.SlopeHeightKeys", "Scroll / Hold {0}"), EKeys::LeftControl.GetDisplayName())};
}

FKeyPanelRow FKeyPanelRows::SlopeHeightFromRamp()
{
	return FKeyPanelRow{
		LOCTEXT("Setting.HeightFromRamp", "Height: from the ramp"),
		LOCTEXT("Setting.RampKeys", "Aim at a ramp")};
}

FKeyPanelRow FKeyPanelRows::CurveHeight(double EndDrop)
{
	return FKeyPanelRow{HeightLabel(EndDrop), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::CurveSideways(double EndDrop, bool bTurnsRight)
{
	const FText Label = bTurnsRight
							? LOCTEXT("Setting.SideRight", "Side: {0} m right")
							: LOCTEXT("Setting.SideLeft", "Side: {0} m left");
	return FKeyPanelRow{FText::Format(Label, WholeMetres(EndDrop)), AimOrScroll()};
}

FKeyPanelRow FKeyPanelRows::ArchSpan(double Span)
{
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.ArchSpan", "Span: {0} m"), WholeMetres(Span)),
		LOCTEXT("Setting.ArchSpanKeys", "Aim")};
}

FKeyPanelRow FKeyPanelRows::ArchHeight(double Height)
{
	return FKeyPanelRow{
		FText::Format(LOCTEXT("Setting.ArchHeight", "Height: {0} m"), WholeMetres(Height)),
		AimOrScroll()};
}

FText FKeyPanelRows::HeightLabel(double EndDrop)
{
	if (IsAboutLevel(EndDrop))
	{
		return LOCTEXT("Setting.HeightLevel", "Height: level");
	}
	const FText Label = EndDrop < 0.0
							? LOCTEXT("Setting.HeightUp", "Height: {0} m up")
							: LOCTEXT("Setting.HeightDown", "Height: {0} m down");
	return FText::Format(Label, WholeMetres(EndDrop));
}

bool FKeyPanelRows::IsAboutLevel(double Distance)
{
	return FMath::Abs(Distance) < 50.0;
}

FText FKeyPanelRows::WholeMetres(double Distance)
{
	const FNumberFormattingOptions NoFraction = FNumberFormattingOptions().SetMaximumFractionalDigits(0);
	return FText::AsNumber(FMath::Abs(Distance) / 100.0, &NoFraction);
}

FText FKeyPanelRows::AimOrScroll()
{
	return LOCTEXT("Setting.JCurveHeightKeys", "Aim / Scroll");
}

#undef LOCTEXT_NAMESPACE
