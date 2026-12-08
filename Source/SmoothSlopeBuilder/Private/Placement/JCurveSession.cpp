#include "Placement/JCurveSession.h"

#include "Config/BuilderConfig.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"
#include "Placement/FacingSettingRow.h"
#include "Placement/HeightSettingRow.h"
#include "Placement/PlacementSettingRow.h"

FJCurveRequest FJCurveSession::RequestTowardsAim()
{
	const EStartPose Pose = StartPose();
	if (Pose != WheelStepsPose)
	{
		WheelSteps = 0;
		WheelStepsPose = Pose;
	}
	const int32 SideTowardAim = Pose == EStartPose::OnEdge ? Start.GetSideFacingAway() : ExitSideTowardAim();
	FJCurveRequest Request = RequestLeaving(Pose == EStartPose::Upright ? (SideTowardAim + 2) % 4 : SideTowardAim);
	Request.BendInFoundations = FBuilderSettings::Local().GetBendSize();
	Request.bBendsBackOver = BendsBackOver();
	Request.bOpensDown = Pose == EStartPose::Upright;
	switch (Pose)
	{
	case EStartPose::OnEdge:
		AimReachAlong(Request);
		AimEndBeside(Request);
		break;
	case EStartPose::Upright:
		AimArch(Request);
		break;
	default:
		AimReachAlong(Request);
		AimEndAbove(Request);
		break;
	}
	return Request;
}

void FJCurveSession::AimReachAlong(FJCurveRequest& Request) const
{
	const double AimAlong = FVector::DotProduct(Request.Direction(), LevelChordToAim());
	const double PieceLength = Piece.GetSize().ClampedLength();
	const int32 AimedReach = FMath::RoundToInt((AimAlong - 0.5 * PieceLength) / PieceLength);
	Request.ReachInFoundations = FMath::Clamp(AimedReach, Request.BendInFoundations, FSlopeLimits::MaxLengthInFoundations);
}

void FJCurveSession::AimEndAbove(FJCurveRequest& Request) const
{
	const double StartTop = Request.StartPivot.Z + 0.5 * Piece.GetSize().ClampedThickness();
	const int32 AimedSteps = FMath::RoundToInt((StartTop - AimPoint.Z) / FSlopeLimits::EndHeightStep) - WheelSteps;
	const int32 EndSteps = FMath::Clamp(AimedSteps, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
	Request.Placement = ECurvePlacement::Vertical;
	Request.EndDrop = EndSteps * FSlopeLimits::EndHeightStep;
}

void FJCurveSession::AimEndBeside(FJCurveRequest& Request) const
{
	const double Aside = FVector::DotProduct(LevelChordToAim(), FLevelDirections::RightOf(Request.Direction()));
	const double InnerFace = 0.5 * Piece.GetSize().ClampedThickness();
	const int32 AimedSteps = -FMath::RoundToInt((FMath::Abs(Aside) - InnerFace) / FSlopeLimits::EndHeightStep) - WheelSteps;
	const int32 EndSteps = FMath::Clamp(AimedSteps, -FSlopeLimits::MaxEndHeightSteps, 0);
	Request.Placement = Aside >= 0.0 ? ECurvePlacement::HorizontalRight : ECurvePlacement::HorizontalLeft;
	Request.EndDrop = EndSteps * FSlopeLimits::EndHeightStep;
}

void FJCurveSession::AimArch(FJCurveRequest& Request) const
{
	const FPieceSize& Size = Piece.GetSize();
	const double PieceLength = Size.ClampedLength();
	Request.Placement = ECurvePlacement::Vertical;
	const double Across = FVector::DotProduct(Request.TowardEnd(), LevelChordToAim());
	const int32 SpanSteps = FMath::RoundToInt((Across - 0.5 * Size.ClampedThickness()) / FSlopeLimits::EndHeightStep);
	Request.EndDrop = -FMath::Clamp(SpanSteps, 0, FSlopeLimits::MaxEndHeightSteps) * FSlopeLimits::EndHeightStep;
	const double FootHeight = Request.StartPivot.Z - 0.5 * PieceLength;
	const int32 AimedReach = FMath::RoundToInt((AimPoint.Z - FootHeight) / PieceLength) - 1 + WheelSteps;
	Request.ReachInFoundations = FMath::Clamp(AimedReach, Request.BendInFoundations, FSlopeLimits::MaxLengthInFoundations);
}

EStartPose FJCurveSession::StartPose() const
{
	const FBuilderSettings& Settings = FBuilderSettings::Local();
	if (Settings.IsHorizontal(GetKind()))
	{
		return EStartPose::OnEdge;
	}
	return FBuilderSettings::UsesFlip(GetKind()) && Settings.IsFlipped(GetKind()) ? EStartPose::Upright : EStartPose::Flat;
}

FTransform FJCurveSession::StartPieceTransform() const
{
	return FJCurvePlanner::StartPiece(PlannedRequest);
}

bool FJCurveSession::TryChooseStart()
{
	if (!TPlacedStartSession::TryChooseStart())
	{
		return false;
	}
	WheelSteps = 0;
	return true;
}

void FJCurveSession::ScrollWhileChoosingEnd(int32 Delta)
{
	WheelSteps += Delta > 0 ? 1 : -1;
}

void FJCurveSession::AddSettingRows(TArray<FSettingRow>& OutRows) const
{
	TPlacedStartSession::AddSettingRows(OutRows);
	const FBuilderSettings& Settings = FBuilderSettings::Local();
	const bool bIsHorizontal = Settings.IsHorizontal(GetKind());
	OutRows.Add(FPlacementSettingRow::Make(bIsHorizontal));
	if (FBuilderSettings::UsesFlip(GetKind()) && !bIsHorizontal)
	{
		OutRows.Add(FFacingSettingRow::Make(Settings.IsFlipped(GetKind()) ? EFacing::Down : EFacing::Side));
	}
	OutRows.Add(FSettingRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Bend", "Bend: {0} m"), FText::AsNumber(BendMetres())),
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.BendKeys", "{0} + Scroll"), FBuilderConfig::BendKey().GetDisplayName())});
	if (Step == ESessionStep::ChoosingEnd && bHasPlannedRequest)
	{
		AddEndRows(OutRows);
	}
}

void FJCurveSession::AddEndRows(TArray<FSettingRow>& OutRows) const
{
	const FText AimOrScroll = NSLOCTEXT("SmoothSlopeBuilder", "Setting.JCurveHeightKeys", "Aim / Scroll");
	if (PlannedRequest.FormsArch())
	{
		const FPieceSize& Size = Piece.GetSize();
		const double Span = FMath::Abs(PlannedRequest.EndDrop) + Size.ClampedThickness();
		const double Height = (PlannedRequest.ReachInFoundations + 1) * Size.ClampedLength();
		OutRows.Add(FHeightSettingRow::MakeArchSpan(Span, NSLOCTEXT("SmoothSlopeBuilder", "Setting.ArchSpanKeys", "Aim")));
		OutRows.Add(FHeightSettingRow::MakeArchHeight(Height, AimOrScroll));
		return;
	}
	if (PlannedRequest.IsHorizontal())
	{
		OutRows.Add(FHeightSettingRow::MakeSideways(PlannedRequest.EndDrop, PlannedRequest.Placement == ECurvePlacement::HorizontalRight, AimOrScroll));
		return;
	}
	OutRows.Add(FHeightSettingRow::Make(PlannedRequest.EndDrop, AimOrScroll));
}

double FJCurveSession::BendMetres() const
{
	return FBuilderSettings::Local().GetBendSize() * Piece.GetSize().ClampedLength() / 100.0;
}

FString FJCurveSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	const TCHAR* PlacementName = PlannedRequest.FormsArch()
		? TEXT("arch")
		: PlannedRequest.Placement == ECurvePlacement::Vertical
		? (PlannedRequest.Climbs() ? TEXT("up") : TEXT("down"))
		: (PlannedRequest.Placement == ECurvePlacement::HorizontalRight ? TEXT("right") : TEXT("left"));
	return FString::Printf(
		TEXT("%s: built %d pieces of %s (%s %.0f cm, reach %d, bend %d, %d wide; %d bend pieces, largest step %.2f deg, %.3f to %.3f long)"),
		*FBuilderSettings::NameOf(GetKind()).ToString(), Plan.Foundations.Num(), *BuildClassName(), PlacementName,
		FMath::Abs(PlannedRequest.EndDrop), PlannedRequest.ReachInFoundations, PlannedRequest.BendInFoundations, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
