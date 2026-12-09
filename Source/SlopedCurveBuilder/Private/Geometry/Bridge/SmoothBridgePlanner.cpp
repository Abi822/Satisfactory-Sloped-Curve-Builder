#include "Geometry/Bridge/SmoothBridgePlanner.h"
#include "Geometry/Bridge/BridgeStretch.h"
#include "Geometry/Common/BowedPieceSolver.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/LevelFrame.h"
#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/VerticalFrame.h"

FBuildPlan FSmoothBridgePlanner::Plan(const FBridgeRequest& Request)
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
	for (const FPlannedPiece& PlannedPiece : PlacedLane.Pieces)
	{
		PlacedTransforms.Add(PlannedPiece.Transform);
	}
	FBuildPlan Plan;
	Plan.Summary = PlacedLane.Summary;
	FLaneLayout::SpreadAcross(PlacedTransforms, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Request.Direction()), Plan.Pieces);
	return Plan;
}

FBuildPlan FSmoothBridgePlanner::PlanConcentricLanes(const FBridgeRequest& Request, FBuildPlan PlacedLane)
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
		PlacedLane.Summary.NoteScalesOf(LanePlan.Summary);
	}
	return PlacedLane;
}

FBuildPlan FSmoothBridgePlanner::PlanLane(const FBridgeRequest& Request)
{
	if (Request.bArches)
	{
		return PlanArch(Request);
	}
	return Request.bBendsSideways ? PlanSideBend(Request) : PlanOverGap(Request);
}

FBuildPlan FSmoothBridgePlanner::PlanArch(const FBridgeRequest& Request)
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
	const TOptional<FBridgeStretch> Arch = WithBowedShape(Stretch, MiddleHeight, 1);
	return Arch ? LayStretch(Request, *Arch) : FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
}

FBuildPlan FSmoothBridgePlanner::PlanOverGap(const FBridgeRequest& Request)
{
	if (!SpanFits(GapFrom(Request, Request.Start.TopEdge)))
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}
	const TOptional<FBridgeStretch> Plain = PlainStretch(Request);
	if (!Plain)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	if (Request.MiddleLiftSteps == 0)
	{
		return LayStretch(Request, *Plain);
	}
	const double MiddleHeight = Plain->MiddleHeight() + Request.MiddleLiftSteps * FBuildLimits::EndHeightStep;
	const TOptional<FBridgeStretch> Bowed = BowedStretch(Request, *Plain, MiddleHeight);
	return Bowed ? LayStretch(Request, *Bowed) : FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
}

TOptional<FBridgeStretch> FSmoothBridgePlanner::PlainStretch(const FBridgeRequest& Request)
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

TOptional<FBridgeStretch> FSmoothBridgePlanner::BowedStretch(const FBridgeRequest& Request, const FBridgeStretch& Plain, double MiddleHeight)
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
	TOptional<FSideShape> Shape = PlainShapeOver(Stretch.Gap);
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
	if (!Shape || !Shape->LayOver(Stretch.Gap).LandsOn(Stretch.Gap.EndPoint(), 1.0))
	{
		return {};
	}
	Stretch.Shape = MoveTemp(*Shape);
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::LeavingFlat(const FBridgeRequest& Request)
{
	FBridgeStretch Stretch;
	Stretch.Origin = Request.Start.TopEdge;
	Stretch.Gap = GapFrom(Request, Stretch.Origin);
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::LeavingVertically(const FBridgeRequest& Request, bool bLeavesUpward)
{
	const double Thickness = Request.PieceSize.ClampedThickness();
	const double OriginShift = bLeavesUpward ? -(Request.UprightInset + 0.5 * Thickness) : Thickness;
	FBridgeStretch Stretch;
	Stretch.Origin = Request.Start.TopEdge + Request.Direction() * OriginShift;
	Stretch.Gap = GapFrom(Request, Stretch.Origin);
	Stretch.Gap.StartTilt = (bLeavesUpward ? -1.0 : 1.0) * UE_DOUBLE_HALF_PI;
	Stretch.Gap.StartFaceLean = Stretch.Gap.StartTilt;
	Stretch.Gap.LowestPeakTilt = FMath::Min(Stretch.Gap.StartTilt, Stretch.Gap.EndTilt);
	Stretch.Gap.HighestPeakTilt = FMath::Max(Stretch.Gap.StartTilt, Stretch.Gap.EndTilt);
	Stretch.Gap.LargestAllowedStartStep = FMath::DegreesToRadians(FBuildLimits::BridgeVerticalLeaveMaxStartStepDegrees);
	Stretch.bLeavesVertically = true;
	return Stretch;
}

FBridgeStretch FSmoothBridgePlanner::Arching(const FBridgeRequest& Request)
{
	FBridgeStretch Stretch;
	Stretch.Origin = Request.Start.TopEdge;
	Stretch.Gap = GapFrom(Request, Stretch.Origin);
	Stretch.Gap.StartTilt = -UE_DOUBLE_HALF_PI;
	Stretch.Gap.StartFaceLean = -UE_DOUBLE_HALF_PI;
	Stretch.Gap.EndTilt = UE_DOUBLE_HALF_PI;
	Stretch.Gap.EndFaceLean = UE_DOUBLE_HALF_PI;
	Stretch.Gap.LowestPeakTilt = -UE_DOUBLE_HALF_PI;
	Stretch.Gap.HighestPeakTilt = UE_DOUBLE_HALF_PI;
	Stretch.bLeavesVertically = true;
	return Stretch;
}

FSideViewGap FSmoothBridgePlanner::GapFrom(const FBridgeRequest& Request, const FVector& Origin)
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

bool FSmoothBridgePlanner::SpanFits(const FSideViewGap& Gap)
{
	return Gap.Span >= 1.0 && Gap.Span <= FBuildLimits::MaxLengthInPieces * Gap.PieceLength;
}

FBuildPlan FSmoothBridgePlanner::LayStretch(const FBridgeRequest& Request, const FBridgeStretch& Stretch)
{
	const FVerticalFrame Frame(Stretch.Origin, Request.Direction(), FRotator(0.0, Request.YawDegrees, 0.0).Quaternion());
	const double PieceLength = Stretch.Gap.PieceLength;
	return LayShape(Stretch.Gap, Stretch.Shape, [&Frame, PieceLength](const FSidePose& Pose)
	{
		return Frame.Place(Pose, PieceLength);
	});
}

FBuildPlan FSmoothBridgePlanner::PlanSideBend(const FBridgeRequest& Request)
{
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const bool bEndsAreLevel = Request.Start.IsLevel() && Request.End.IsLevel()
		&& FMath::Abs(Between.Z) <= FBuildLimits::BridgeLevelHeightTolerance;
	if (!bEndsAreLevel)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeBendNotLevel);
	}

	const FVector Direction = Request.Direction();
	const FVector Right = FLevelDirections::RightOf(Direction);
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceWidth = Request.PieceSize.ClampedWidth();
	const double Aside = FVector::DotProduct(Between, Right);
	const bool bTurnsCorner = Request.EndQuarterTurns != 0;
	const double TurnSign = bTurnsCorner ? static_cast<double>(Request.EndQuarterTurns) : (Aside >= 0.0 ? 1.0 : -1.0);
	const double CornerReach = bTurnsCorner ? 0.5 * PieceWidth : 0.0;

	FSideViewGap Gap;
	Gap.PieceLength = PieceLength;
	Gap.PieceThickness = PieceWidth;
	Gap.Span = FVector::DotProduct(Between, Direction) + CornerReach;
	Gap.Drop = TurnSign * Aside + CornerReach;
	Gap.bSharesSagOverlap = true;
	if (bTurnsCorner)
	{
		Gap.EndTilt = UE_DOUBLE_HALF_PI;
		Gap.EndFaceLean = UE_DOUBLE_HALF_PI;
		Gap.LowestPeakTilt = 0.0;
		Gap.HighestPeakTilt = UE_DOUBLE_HALF_PI;
	}
	else
	{
		Gap.LargestAllowedStep = FMath::DegreesToRadians(FBuildLimits::BridgeSideShiftMaxStepDegrees);
	}
	if (Gap.Span < 1.0 || Gap.Drop < 1.0 || Gap.Span > FBuildLimits::MaxLengthInPieces * PieceLength)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}

	const FVector OuterCorner = Request.Start.TopEdge
		- Right * (TurnSign * 0.5 * PieceWidth)
		- FVector::UpVector * (0.5 * Request.PieceSize.ClampedThickness());
	const TOptional<FSideShape> Shape = PlainShapeOver(Gap);
	if (!Shape)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	const FLevelFrame Frame = FLevelFrame::Turning(OuterCorner, Direction, TurnSign);
	return LayShape(Gap, *Shape, [&Frame, PieceLength](const FSidePose& Pose)
	{
		return Frame.Place(Pose.Pivot, Pose.Tilt, Pose.Length, PieceLength);
	});
}

TOptional<FSideShape> FSmoothBridgePlanner::PlainShapeOver(const FSideViewGap& Gap)
{
	const FStretchedPieceSolver Solver(Gap);
	const TOptional<FStretchedShape> Shape = Solver.FindGentlestShape();
	if (!Shape || Shape->LargestStep > Gap.LargestAllowedStep + 1.e-9)
	{
		return {};
	}
	FSideShape SideShape = Solver.SideShapeOf(*Shape);
	if (!SideShape.LayOver(Gap).LandsOn(Gap.EndPoint(), 1.0))
	{
		return {};
	}
	return SideShape;
}

FBuildPlan FSmoothBridgePlanner::LayShape(const FSideViewGap& Gap, const FSideShape& Shape, TFunctionRef<FTransform(const FSidePose&)> PlacePose)
{
	const FSideLayout Layout = Shape.LayOver(Gap);
	FBuildPlan Plan;
	Plan.Summary = Shape.Summary;
	for (int32 Index = 0; Index < Layout.Poses.Num(); ++Index)
	{
		const FTransform Transform = PlacePose(Layout.Poses[Index]);
		Plan.Pieces.Add(FPlannedPiece{Transform, Index % 2 == 1});
		Plan.Summary.NoteScaleOf(Transform);
	}
	return Plan;
}
