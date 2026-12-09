#include "Sessions/CurveSession.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"

FCurveRequest FCurveSession::RequestTowardsAim()
{
	const EStartPose Pose = StartPose();
	if (Pose != WheelStepsPose)
	{
		WheelSteps = 0;
		WheelStepsPose = Pose;
	}
	const int32 SideTowardAim = Pose == EStartPose::OnEdge || Start.LeavesFixedSide() ? Start.GetSideFacingAway() : ExitSideTowardAim();
	FCurveRequest Request = RequestLeaving(Pose == EStartPose::Upright ? (SideTowardAim + 2) % 4 : SideTowardAim);
	Request.BendInPieces = FBuilderChoices::Local().GetCurveBendSize();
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

void FCurveSession::AimReachAlong(FCurveRequest &Request) const
{
	const double AimAlong = FVector::DotProduct(Request.Direction(), LevelOffsetToAim());
	const double PieceLength = Piece.GetSize().ClampedLength();
	const int32 AimedReach = FMath::RoundToInt((AimAlong - 0.5 * PieceLength) / PieceLength);
	Request.ReachInPieces = FMath::Clamp(AimedReach, Request.BendInPieces, FBuildLimits::MaxLengthInPieces);
}

void FCurveSession::AimEndAbove(FCurveRequest &Request) const
{
	const int32 AimedSteps = FMath::RoundToInt((Request.StartTopHeight() - AimedEnd().Z) / FBuildLimits::EndHeightStep) - WheelSteps;
	const int32 EndSteps = FBuildLimits::ClampEndHeightSteps(AimedSteps);
	const bool bClimbs = EndSteps <= 0;
	const int32 FewestSteps = FewestEndSteps(Request, bClimbs);
	const int32 FittingSteps = FMath::Abs(EndSteps) < FewestSteps ? (bClimbs ? -FewestSteps : FewestSteps) : EndSteps;
	Request.Placement = ECurvePlacement::Vertical;
	Request.EndDrop = FittingSteps * FBuildLimits::EndHeightStep;
}

int32 FCurveSession::FewestEndSteps(const FCurveRequest &Request, bool bClimbs) const
{
	const FPieceSize &Size = Piece.GetSize();
	const double BendSize = Request.BendInPieces * Size.ClampedLength();
	const double NeededHeight = Request.BendCountAlongPath() * BendSize - (bClimbs ? Size.ClampedThickness() : 0.0);
	return FMath::Clamp(FMath::CeilToInt((NeededHeight - 0.5) / FBuildLimits::EndHeightStep), 0, FBuildLimits::MaxEndHeightSteps);
}

void FCurveSession::AimEndBeside(FCurveRequest &Request) const
{
	const double Aside = FVector::DotProduct(LevelOffsetToAim(), FLevelDirections::RightOf(Request.Direction()));
	const double InnerFace = 0.5 * Piece.GetSize().ClampedThickness();
	const int32 AimedSteps = -FMath::RoundToInt((FMath::Abs(Aside) - InnerFace) / FBuildLimits::EndHeightStep) - WheelSteps;
	const int32 EndSteps = FMath::Clamp(AimedSteps, -FBuildLimits::MaxEndHeightSteps, -FewestEndSteps(Request, true));
	Request.Placement = Aside >= 0.0 ? ECurvePlacement::HorizontalRight : ECurvePlacement::HorizontalLeft;
	Request.EndDrop = EndSteps * FBuildLimits::EndHeightStep;
}

void FCurveSession::AimArch(FCurveRequest &Request) const
{
	const FPieceSize &Size = Piece.GetSize();
	const double PieceLength = Size.ClampedLength();
	Request.Placement = ECurvePlacement::Vertical;
	const double Across = FVector::DotProduct(Request.TowardEnd(), LevelOffsetToAim());
	const int32 SpanSteps = FMath::RoundToInt((Across - 0.5 * Size.ClampedThickness()) / FBuildLimits::EndHeightStep);
	Request.EndDrop = -FMath::Clamp(SpanSteps, FewestEndSteps(Request, true), FBuildLimits::MaxEndHeightSteps) * FBuildLimits::EndHeightStep;
	const double FootHeight = Request.StartPivot.Z - 0.5 * PieceLength;
	const int32 AimedReach = FMath::RoundToInt((AimedEnd().Z - FootHeight) / PieceLength) - 1 + WheelSteps;
	Request.ReachInPieces = FMath::Clamp(AimedReach, Request.BendInPieces, FBuildLimits::MaxLengthInPieces);
}

EStartPose FCurveSession::StartPose() const
{
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	if (Choices.IsHorizontal(GetShape()))
	{
		return EStartPose::OnEdge;
	}
	return FBuilderChoices::CanFlip(GetShape()) && Choices.IsFlipped(GetShape()) ? EStartPose::Upright : EStartPose::Flat;
}

bool FCurveSession::LaysWidthAlongPath() const
{
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	return Choices.IsHorizontal(GetShape()) != Choices.IsOnItsSide(GetShape());
}

FTransform FCurveSession::StartPieceTransform(const FCurveRequest &Request) const
{
	return FCurvePlanner::StartPiece(Request);
}

bool FCurveSession::TryChooseStart()
{
	if (!TPlacedStartSession::TryChooseStart())
	{
		return false;
	}
	WheelSteps = 0;
	return true;
}

void FCurveSession::ScrollWhileChoosingEnd(int32 Delta)
{
	WheelSteps += Delta > 0 ? 1 : -1;
}

void FCurveSession::AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const
{
	TPlacedStartSession::AddKeyPanelRows(OutRows);
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	const bool bIsHorizontal = Choices.IsHorizontal(GetShape());
	OutRows.Add(FKeyPanelRows::Placement(bIsHorizontal));
	if (Piece.CanLieWidthAlongPath())
	{
		OutRows.Add(FKeyPanelRows::Side(Choices.IsOnItsSide(GetShape())));
	}
	if (FBuilderChoices::CanFlip(GetShape()) && !bIsHorizontal)
	{
		OutRows.Add(FKeyPanelRows::Facing(Choices.IsFlipped(GetShape())));
	}
	OutRows.Add(FKeyPanelRows::Bend(BendMetres()));
	if (Step == ESessionStep::ChoosingEnd && bHasPlannedRequest)
	{
		AddEndRows(OutRows);
	}
}

void FCurveSession::AddEndRows(TArray<FKeyPanelRow> &OutRows) const
{
	if (PlannedRequest.FormsArch())
	{
		const FPieceSize &Size = Piece.GetSize();
		OutRows.Add(FKeyPanelRows::ArchSpan(FMath::Abs(PlannedRequest.EndDrop) + Size.ClampedThickness()));
		OutRows.Add(FKeyPanelRows::ArchHeight((PlannedRequest.ReachInPieces + 1) * Size.ClampedLength()));
		return;
	}
	if (PlannedRequest.IsHorizontal())
	{
		OutRows.Add(FKeyPanelRows::CurveSideways(PlannedRequest.EndDrop, PlannedRequest.Placement == ECurvePlacement::HorizontalRight));
		return;
	}
	OutRows.Add(FKeyPanelRows::CurveHeight(PlannedRequest.EndDrop));
}

double FCurveSession::BendMetres() const
{
	return FBuilderChoices::Local().GetCurveBendSize() * Piece.GetSize().ClampedLength() / 100.0;
}

FString FCurveSession::DescribeBuild() const
{
	const FShapeSummary &Shape = Plan.Summary;
	const TCHAR *PlacementName = PlannedRequest.FormsArch()
									 ? TEXT("arch")
								 : PlannedRequest.Placement == ECurvePlacement::Vertical
									 ? (PlannedRequest.Climbs() ? TEXT("up") : TEXT("down"))
									 : (PlannedRequest.Placement == ECurvePlacement::HorizontalRight ? TEXT("right") : TEXT("left"));
	return FString::Printf(
		TEXT("%s: built %d pieces of %s (%s %.0f cm, reach %d, bend %d, %d wide; %d bend pieces, largest step %.2f deg, %.3f to %.3f long)"),
		*FBuilderChoices::NameOf(GetShape()).ToString(), Plan.Pieces.Num(), *BuildClassName(), PlacementName,
		FMath::Abs(PlannedRequest.EndDrop), PlannedRequest.ReachInPieces, PlannedRequest.BendInPieces, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
