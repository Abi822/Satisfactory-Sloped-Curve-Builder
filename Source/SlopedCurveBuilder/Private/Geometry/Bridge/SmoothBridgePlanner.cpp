#include "Geometry/Bridge/SmoothBridgePlanner.h"
#include "Geometry/Bridge/BridgeStretch.h"
#include "Geometry/Common/BowedPieceSolver.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/LevelFrame.h"
#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/VerticalFrame.h"

namespace SmoothBridgeLimits
{
	constexpr double ShortestSpan = 1.0;
}

FBuildPlan FSmoothBridgePlanner::Plan(const FBridgeRequest &Request)
{
	FBuildPlan PlacedLane = PlanLane(Request);
	if (!PlacedLane.CanBuild() || Request.LaneCount <= 1)
	{
		return PlacedLane;
	}
	if (Request.EndQuarterTurns != 0)
	{
		return PlanConcentricLanes(Request, MoveTemp(PlacedLane));
	}

	TArray<FTransform> PlacedTransforms;
	for (const FPlannedPiece &PlannedPiece : PlacedLane.Pieces)
	{
		PlacedTransforms.Add(PlannedPiece.Transform);
	}
	PlacedLane.Pieces.Reset();
	FLaneLayout::SpreadAcross(PlacedTransforms, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Request.Direction()), PlacedLane);
	return PlacedLane;
}

FBuildPlan FSmoothBridgePlanner::PlanConcentricLanes(const FBridgeRequest &Request, FBuildPlan PlacedLane)
{
	const FVector StartRight = FLevelDirections::RightOf(Request.Direction());
	const FVector EndRight = FLevelDirections::RightOf(Request.EntryDirection());
	const FLaneLayout::FLaneOffsets LaneOffsets = FLaneLayout::Offsets(Request.LaneCount, Request.PieceSize.ClampedWidth());
	const int32 PlacedLaneIndex = FLaneLayout::PlacedLaneIndex(Request.LaneCount);
	for (int32 Lane = 0; Lane < LaneOffsets.Num(); ++Lane)
	{
		if (Lane == PlacedLaneIndex)
		{
			continue;
		}
		FBridgeRequest LaneRequest = Request;
		LaneRequest.Start.TopEdge += StartRight * LaneOffsets[Lane];
		LaneRequest.End.TopEdge += EndRight * LaneOffsets[Lane];
		const FBuildPlan LanePlan = PlanLane(LaneRequest);
		if (!LanePlan.CanBuild())
		{
			return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
		}
		PlacedLane.Pieces.Append(LanePlan.Pieces);
		PlacedLane.Summary.NoteScale(LanePlan.Summary.ShortestScale);
		PlacedLane.Summary.NoteScale(LanePlan.Summary.LongestScale);
	}
	return PlacedLane;
}

FBuildPlan FSmoothBridgePlanner::PlanLane(const FBridgeRequest &Request)
{
	if (Request.bArches)
	{
		return PlanArch(Request);
	}
	return Request.bBendsSideways ? PlanSideBend(Request) : PlanOverGap(Request);
}

FBuildPlan FSmoothBridgePlanner::PlanArch(const FBridgeRequest &Request)
{
	const FBridgeStretch Stretch = Arching(Request);
	if (!SpanFits(Stretch.Gap))
	{
		return FBuildPlan::Failed(EBuildProblem::ArchEndNotAimed);
	}
	const TOptional<double> EvenMiddleDrop = FBowedPieceSolver::EvenlyTurningMiddleDrop(Stretch.Gap);
	if (!EvenMiddleDrop)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	const double MiddleHeight = Stretch.Origin.Z - *EvenMiddleDrop + Request.MiddleLiftSteps * FBuildLimits::EndHeightStep;
	return PlanStretch(Request, WithBowedShape(Stretch, MiddleHeight, 1));
}

FBuildPlan FSmoothBridgePlanner::PlanOverGap(const FBridgeRequest &Request)
{
	if (!SpanFits(GapFrom(Request, Request.Start.TopEdge)))
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}
	const TOptional<FBridgeStretch> Plain = PlainStretch(Request);
	if (!Plain || Request.MiddleLiftSteps == 0)
	{
		return PlanStretch(Request, Plain);
	}
	const double MiddleHeight = Plain->MiddleHeight() + Request.MiddleLiftSteps * FBuildLimits::EndHeightStep;
	return PlanStretch(Request, BowedStretch(Request, *Plain, MiddleHeight));
}

TOptional<FBridgeStretch> FSmoothBridgePlanner::PlainStretch(const FBridgeRequest &Request)
{
	const double Rise = Request.End.TopEdge.Z - Request.Start.TopEdge.Z;
	if (Request.bCanLeaveVertically && FMath::Abs(Rise) > FBuildLimits::BridgeLevelHeightTolerance)
	{
		if (TOptional<FBridgeStretch> Vertical = WithPlainShape(LeavingVertically(Request, Rise > 0.0)))
		{
			return Vertical;
		}
	}
	FBridgeStretch Flat = LeavingFlat(Request);
	if (TOptional<FBridgeStretch> Gentle = WithPlainShape(Flat))
	{
		return Gentle;
	}
	const double SteepestTilt = FMath::DegreesToRadians(FBuildLimits::BridgeSteepestTiltDegrees);
	Flat.Gap.LowestPeakTilt = -SteepestTilt;
	Flat.Gap.HighestPeakTilt = SteepestTilt;
	return WithPlainShape(Flat);
}

TOptional<FBridgeStretch> FSmoothBridgePlanner::BowedStretch(const FBridgeRequest &Request, const FBridgeStretch &Plain, double MiddleHeight)
{
	const int32 FewestPieces = Plain.Shape.Tilts.Num();
	if (Plain.bLeavesVertically)
	{
		const bool bLeavesUpward = MiddleHeight > Request.Start.TopEdge.Z;
		if (TOptional<FBridgeStretch> Vertical = WithBowedShape(LeavingVertically(Request, bLeavesUpward), MiddleHeight, FewestPieces))
		{
			return Vertical;
		}
	}
	return WithBowedShape(LeavingFlat(Request), MiddleHeight, FewestPieces);
}

TOptional<FBridgeStretch> FSmoothBridgePlanner::WithPlainShape(FBridgeStretch Stretch)
{
	if (!SpanFits(Stretch.Gap))
	{
		return {};
	}
	TOptional<FSideShape> Shape = FStretchedPieceSolver(Stretch.Gap).FindLandingShape();
	if (!Shape)
	{
		return {};
	}
	Stretch.Shape = MoveTemp(*Shape);
	return Stretch;
}

TOptional<FBridgeStretch> FSmoothBridgePlanner::WithBowedShape(FBridgeStretch Stretch, double MiddleHeight, int32 FewestPieces)
{
	if (!SpanFits(Stretch.Gap))
	{
		return {};
	}
	TOptional<FSideShape> Shape = FBowedPieceSolver(Stretch.Gap, Stretch.Origin.Z - MiddleHeight).FindSmoothestShape(FewestPieces);
	if (!Shape || !Shape->LayOver(Stretch.Gap).LandsOn(Stretch.Gap.EndPoint()))
	{
		return {};
	}
	Stretch.Shape = MoveTemp(*Shape);
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::StretchFrom(const FBridgeRequest &Request, const FVector &Origin)
{
	FBridgeStretch Stretch;
	Stretch.Origin = Origin;
	Stretch.Gap = GapFrom(Request, Origin);
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::LeavingFlat(const FBridgeRequest &Request)
{
	return StretchFrom(Request, Request.Start.TopEdge);
}

FBridgeStretch FSmoothBridgePlanner::LeavingVertically(const FBridgeRequest &Request, bool bLeavesUpward)
{
	const double Thickness = Request.PieceSize.ClampedThickness();
	const double OriginShift = bLeavesUpward ? -(Request.UprightInset + 0.5 * Thickness) : Thickness;
	FBridgeStretch Stretch = StretchFrom(Request, Request.Start.TopEdge + Request.Direction() * OriginShift);
	Stretch.bLeavesVertically = true;
	FSideViewGap &Gap = Stretch.Gap;
	Gap.StartTilt = bLeavesUpward ? -UE_DOUBLE_HALF_PI : UE_DOUBLE_HALF_PI;
	Gap.StartFaceLean = Gap.StartTilt;
	Gap.LowestPeakTilt = FMath::Min(Gap.StartTilt, Gap.EndTilt);
	Gap.HighestPeakTilt = FMath::Max(Gap.StartTilt, Gap.EndTilt);
	Gap.LargestAllowedStartStep = FMath::DegreesToRadians(FBuildLimits::BridgeVerticalLeaveMaxStartStepDegrees);
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::Arching(const FBridgeRequest &Request)
{
	FBridgeStretch Stretch = LeavingFlat(Request);
	Stretch.bLeavesVertically = true;
	FSideViewGap &Gap = Stretch.Gap;
	Gap.EndInQuarterTurn();
	Gap.StartTilt = -UE_DOUBLE_HALF_PI;
	Gap.StartFaceLean = -UE_DOUBLE_HALF_PI;
	Gap.LowestPeakTilt = -UE_DOUBLE_HALF_PI;
	return Stretch;
}

FSideViewGap FSmoothBridgePlanner::GapFrom(const FBridgeRequest &Request, const FVector &Origin)
{
	FSideViewGap Gap;
	Gap.PieceLength = Request.PieceSize.ClampedLength();
	Gap.PieceThickness = Request.PieceSize.ClampedThickness();
	Gap.Span = FVector::DotProduct(Request.End.TopEdge - Origin, Request.Direction());
	Gap.Drop = Origin.Z - Request.End.TopEdge.Z;
	Gap.StartTilt = FMath::DegreesToRadians(Request.Start.TiltDegrees);
	Gap.StartFaceLean = FMath::DegreesToRadians(Request.Start.FaceLeanDegrees);
	Gap.EndTilt = FMath::DegreesToRadians(Request.End.TiltDegrees);
	Gap.EndFaceLean = FMath::DegreesToRadians(Request.End.FaceLeanDegrees);
	return Gap;
}

bool FSmoothBridgePlanner::SpanFits(const FSideViewGap &Gap)
{
	return Gap.Span >= SmoothBridgeLimits::ShortestSpan && Gap.Span <= FBuildLimits::MaxLengthInPieces * Gap.PieceLength;
}

FBuildPlan FSmoothBridgePlanner::PlanStretch(const FBridgeRequest &Request, const TOptional<FBridgeStretch> &Stretch)
{
	if (!Stretch)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	const FVerticalFrame Frame(Stretch->Origin, Request.Direction(), FLevelDirections::Heading(Request.YawDegrees));
	TArray<FTransform> Lane;
	for (const FSidePose &Pose : Stretch->Shape.LayOver(Stretch->Gap).Poses)
	{
		Lane.Add(Frame.Place(Pose, Stretch->Gap.PieceLength));
	}
	return PlanOneLane(Stretch->Shape, Lane);
}

FBuildPlan FSmoothBridgePlanner::PlanSideBend(const FBridgeRequest &Request)
{
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const bool bEndsAreLevel = Request.Start.IsLevel() && Request.End.IsLevel() && FMath::Abs(Between.Z) <= FBuildLimits::BridgeLevelHeightTolerance;
	if (!bEndsAreLevel)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeBendNotLevel);
	}

	const FVector Direction = Request.Direction();
	const FVector Right = FLevelDirections::RightOf(Direction);
	const double Aside = FVector::DotProduct(Between, Right);
	double TurnSign = Request.EndQuarterTurns;
	if (Request.EndQuarterTurns == 0)
	{
		TurnSign = Aside >= 0.0 ? 1.0 : -1.0;
	}
	const FSideViewGap Gap = SideBendGap(Request, FVector::DotProduct(Between, Direction), TurnSign * Aside);
	if (!SpanFits(Gap) || Gap.Drop < SmoothBridgeLimits::ShortestSpan)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}
	const TOptional<FSideShape> Shape = FStretchedPieceSolver(Gap).FindLandingShape();
	if (!Shape)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}

	const FVector StartCentre = Request.Start.TopEdge - FVector::UpVector * (0.5 * Request.PieceSize.ClampedThickness());
	const FVector OuterCorner = StartCentre - Right * (TurnSign * 0.5 * Request.PieceSize.ClampedWidth());
	const FLevelFrame Frame = FLevelFrame::Turning(OuterCorner, Direction, TurnSign);
	TArray<FTransform> Lane;
	for (const FSidePose &Pose : Shape->LayOver(Gap).Poses)
	{
		Lane.Add(Frame.Place(Pose.Pivot, Pose.Tilt, Pose.Length, Gap.PieceLength));
	}
	return PlanOneLane(*Shape, Lane);
}

FSideViewGap FSmoothBridgePlanner::SideBendGap(const FBridgeRequest &Request, double Ahead, double Outward)
{
	const double PieceWidth = Request.PieceSize.ClampedWidth();
	FSideViewGap Gap;
	Gap.PieceLength = Request.PieceSize.ClampedLength();
	Gap.PieceThickness = PieceWidth;
	Gap.Span = Ahead;
	Gap.Drop = Outward;
	Gap.bSharesSagOverlap = true;
	if (Request.EndQuarterTurns == 0)
	{
		Gap.LargestAllowedStep = FMath::DegreesToRadians(FBuildLimits::BridgeSideShiftMaxStepDegrees);
		return Gap;
	}
	Gap.Span += 0.5 * PieceWidth;
	Gap.Drop += 0.5 * PieceWidth;
	Gap.EndInQuarterTurn();
	return Gap;
}

FBuildPlan FSmoothBridgePlanner::PlanOneLane(const FSideShape &Shape, TConstArrayView<FTransform> Lane)
{
	FBuildPlan Plan;
	Plan.Summary = Shape.Summary;
	Plan.AddLane(Lane);
	return Plan;
}
