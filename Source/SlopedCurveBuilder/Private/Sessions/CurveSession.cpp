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

	FCurveRequest Request = RequestLeaving(ExitSideFor(Pose));
	Request.BendInPieces = FBuilderChoices::Local().GetCurveBendSize();
	Request.bBendsBackOver = BendsBackOver();
	Request.bOpensDown = Pose == EStartPose::Upright;
	switch (Pose)
	{
	case EStartPose::OnEdge:
		AimEndBeside(Request);
		break;
	case EStartPose::Upright:
		AimArch(Request);
		break;
	default:
		AimEndAbove(Request);
		break;
	}
	return Request;
}

int32 FCurveSession::ExitSideFor(EStartPose Pose) const
{
	const bool bSideIsFixed = Pose == EStartPose::OnEdge || Start.IsOnEdge();
	const int32 SideTowardAim = bSideIsFixed ? Start.GetSideFacingAway() : ExitSideTowardAim();
	return Pose == EStartPose::Upright ? (SideTowardAim + 2) % 4 : SideTowardAim;
}

int32 FCurveSession::FittingReach(const FCurveRequest &Request, int32 ReachInPieces)
{
	return FMath::Clamp(ReachInPieces, Request.BendInPieces, FBuildLimits::MaxLengthInPieces);
}

int32 FCurveSession::ReachTowardAim(const FCurveRequest &Request) const
{
	const double AimAlong = FVector::DotProduct(Request.Direction(), LevelOffsetToAim());
	const double PieceLength = Piece.GetSize().ClampedLength();
	return FittingReach(Request, FMath::RoundToInt32((AimAlong - 0.5 * PieceLength) / PieceLength));
}

void FCurveSession::AimEndAbove(FCurveRequest &Request) const
{
	const int32 AimedSteps = FMath::RoundToInt((Request.StartTopHeight() - AimedEnd().Z) / FBuildLimits::EndHeightStep);
	const int32 EndSteps = FBuildLimits::ClampEndHeightSteps(AimedSteps - WheelSteps);
	const bool bClimbs = EndSteps <= 0;
	const int32 FittingSteps = FMath::Max(FMath::Abs(EndSteps), FewestEndSteps(Request, bClimbs));
	Request.ReachInPieces = ReachTowardAim(Request);
	Request.EndDrop = (bClimbs ? -FittingSteps : FittingSteps) * FBuildLimits::EndHeightStep;
}

void FCurveSession::AimEndBeside(FCurveRequest &Request) const
{
	const double Aside = FVector::DotProduct(LevelOffsetToAim(), FLevelDirections::RightOf(Request.Direction()));
	const double InnerFace = 0.5 * Piece.GetSize().ClampedThickness();
	const int32 AimedSteps = FMath::RoundToInt((FMath::Abs(Aside) - InnerFace) / FBuildLimits::EndHeightStep);
	Request.Placement = Aside >= 0.0 ? ECurvePlacement::HorizontalRight : ECurvePlacement::HorizontalLeft;
	Request.ReachInPieces = ReachTowardAim(Request);
	Request.EndDrop = ClimbOf(Request, AimedSteps + WheelSteps);
}

void FCurveSession::AimArch(FCurveRequest &Request) const
{
	const FPieceSize &Size = Piece.GetSize();
	const double Across = FVector::DotProduct(Request.TowardEnd(), LevelOffsetToAim());
	const int32 SpanSteps = FMath::RoundToInt((Across - 0.5 * Size.ClampedThickness()) / FBuildLimits::EndHeightStep);
	Request.EndDrop = ClimbOf(Request, SpanSteps);

	const double PieceLength = Size.ClampedLength();
	const double FootHeight = Request.StartPivot.Z - 0.5 * PieceLength;
	const int32 HeightInPieces = FMath::RoundToInt((AimedEnd().Z - FootHeight) / PieceLength);
	Request.ReachInPieces = FittingReach(Request, HeightInPieces - 1 + WheelSteps);
}

double FCurveSession::ClimbOf(const FCurveRequest &Request, int32 Steps) const
{
	return -FMath::Clamp(Steps, FewestEndSteps(Request, true), FBuildLimits::MaxEndHeightSteps) * FBuildLimits::EndHeightStep;
}

int32 FCurveSession::FewestEndSteps(const FCurveRequest &Request, bool bClimbs) const
{
	const FPieceSize &Size = Piece.GetSize();
	const double BendSize = Request.BendInPieces * Size.ClampedLength();
	const double NeededHeight = Request.BendCountAlongPath() * BendSize - (bClimbs ? Size.ClampedThickness() : 0.0);
	return FMath::Clamp(FMath::CeilToInt((NeededHeight - 0.5) / FBuildLimits::EndHeightStep), 0, FBuildLimits::MaxEndHeightSteps);
}

EStartPose FCurveSession::StartPose() const
{
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	if (Choices.IsHorizontal(GetShape()))
	{
		return EStartPose::OnEdge;
	}
	const bool bIsFlipped = FBuilderChoices::CanFlip(GetShape()) && Choices.IsFlipped(GetShape());
	return bIsFlipped ? EStartPose::Upright : EStartPose::Flat;
}

bool FCurveSession::WantsWidthAlongPath() const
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
	AddPlacementRows(OutRows);
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	if (FBuilderChoices::CanFlip(GetShape()) && !Choices.IsHorizontal(GetShape()))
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

const TCHAR *FCurveSession::DescribeDirection(const FCurveRequest &Request)
{
	if (Request.FormsArch())
	{
		return TEXT("arch");
	}
	switch (Request.Placement)
	{
	case ECurvePlacement::HorizontalLeft:
		return TEXT("left");
	case ECurvePlacement::HorizontalRight:
		return TEXT("right");
	default:
		return Request.Climbs() ? TEXT("up") : TEXT("down");
	}
}

FString FCurveSession::DescribeBuild() const
{
	const FShapeSummary &Shape = Plan.Summary;
	return FString::Printf(
		TEXT("%s: built %d pieces of %s (%s %.0f cm, reach %d, bend %d, %d wide; %d bend pieces, largest step %.2f deg, %.3f to %.3f long)"),
		*FBuilderChoices::NameOf(GetShape()).ToString(), Plan.Pieces.Num(), *BuildClassName(), DescribeDirection(PlannedRequest),
		FMath::Abs(PlannedRequest.EndDrop), PlannedRequest.ReachInPieces, PlannedRequest.BendInPieces, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
