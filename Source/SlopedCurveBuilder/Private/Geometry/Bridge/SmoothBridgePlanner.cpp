#include "Geometry/Bridge/SmoothBridgePlanner.h"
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
	return Request.bBendsSideways ? PlanSideBend(Request) : PlanOverGap(Request);
}

FBuildPlan FSmoothBridgePlanner::PlanOverGap(const FBridgeRequest& Request)
{
	return Request.MiddleLiftSteps == 0 ? PlanOneStretch(Request) : PlanThroughLiftedMiddle(Request);
}

FBuildPlan FSmoothBridgePlanner::PlanThroughLiftedMiddle(const FBridgeRequest& Request)
{
	const FVector Direction = Request.Direction();
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const double Span = FVector::DotProduct(Between, Direction);
	if (Span < 1.0)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}

	FBridgeEnd Middle;
	Middle.TopEdge = Request.Start.TopEdge
		+ Direction * (0.5 * Span)
		+ FVector::UpVector * (0.5 * Between.Z + Request.MiddleLiftSteps * FBuildLimits::EndHeightStep);
	Middle.TiltDegrees = FMath::RadiansToDegrees(FMath::Atan2(-Between.Z, Span));
	Middle.FaceLeanDegrees = Middle.TiltDegrees;

	FBridgeRequest FirstHalf = Request;
	FirstHalf.End = Middle;
	FBridgeRequest SecondHalf = Request;
	SecondHalf.Start = Middle;
	SecondHalf.bCanLeaveVertically = false;

	FBuildPlan Plan = PlanOneStretch(FirstHalf);
	if (!Plan.CanBuild())
	{
		return Plan;
	}
	const FBuildPlan SecondPlan = PlanOneStretch(SecondHalf);
	if (!SecondPlan.CanBuild())
	{
		return SecondPlan;
	}
	Plan.Pieces.Append(SecondPlan.Pieces);
	Plan.Summary.NoteScalesOf(SecondPlan.Summary);
	for (int32 Index = 0; Index < Plan.Pieces.Num(); ++Index)
	{
		Plan.Pieces[Index].bIsSecondOfPair = Index % 2 == 1;
	}
	return Plan;
}

FBuildPlan FSmoothBridgePlanner::PlanOneStretch(const FBridgeRequest& Request)
{
	if (Request.bCanLeaveVertically)
	{
		FBuildPlan VerticalPlan = PlanLeavingVertically(Request);
		if (VerticalPlan.CanBuild())
		{
			return VerticalPlan;
		}
	}

	FSideViewGap Gap = GapFrom(Request, Request.Start.TopEdge);
	FBuildPlan GentlePlan = LayOverGap(Request, Request.Start.TopEdge, Gap);
	if (GentlePlan.CanBuild() || GentlePlan.Problem == EBuildProblem::BridgeEndNotAimed)
	{
		return GentlePlan;
	}
	const double SteepestTilt = FMath::DegreesToRadians(FBuildLimits::BridgeSteepestTiltDegrees);
	Gap.LowestPeakTilt = -SteepestTilt;
	Gap.HighestPeakTilt = SteepestTilt;
	return LayOverGap(Request, Request.Start.TopEdge, Gap);
}

FBuildPlan FSmoothBridgePlanner::PlanLeavingVertically(const FBridgeRequest& Request)
{
	const double Rise = Request.End.TopEdge.Z - Request.Start.TopEdge.Z;
	if (FMath::Abs(Rise) <= FBuildLimits::BridgeLevelHeightTolerance)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	const double DownSign = Rise > 0.0 ? -1.0 : 1.0;
	const double Thickness = Request.PieceSize.ClampedThickness();
	const double OriginShift = Rise > 0.0 ? -(Request.UprightInset + 0.5 * Thickness) : Thickness;
	const FVector Origin = Request.Start.TopEdge + Request.Direction() * OriginShift;
	FSideViewGap Gap = GapFrom(Request, Origin);
	Gap.StartTilt = DownSign * UE_DOUBLE_HALF_PI;
	Gap.StartFaceLean = Gap.StartTilt;
	Gap.LowestPeakTilt = FMath::Min(Gap.StartTilt, Gap.EndTilt);
	Gap.HighestPeakTilt = FMath::Max(Gap.StartTilt, Gap.EndTilt);
	Gap.LargestAllowedStartStep = FMath::DegreesToRadians(FBuildLimits::BridgeVerticalLeaveMaxStartStepDegrees);
	return LayOverGap(Request, Origin, Gap);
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

FBuildPlan FSmoothBridgePlanner::LayOverGap(const FBridgeRequest& Request, const FVector& Origin, const FSideViewGap& Gap)
{
	if (Gap.Span < 1.0 || Gap.Span > FBuildLimits::MaxLengthInPieces * Gap.PieceLength)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}
	const FVerticalFrame Frame(Origin, Request.Direction(), FRotator(0.0, Request.YawDegrees, 0.0).Quaternion());
	const double PieceLength = Gap.PieceLength;
	return LayAcross(Gap, [&Frame, PieceLength](const FSidePose& Pose)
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
	const FLevelFrame Frame = FLevelFrame::Turning(OuterCorner, Direction, TurnSign);
	return LayAcross(Gap, [&Frame, PieceLength](const FSidePose& Pose)
	{
		return Frame.Place(Pose.Pivot, Pose.Tilt, Pose.Length, PieceLength);
	});
}

FBuildPlan FSmoothBridgePlanner::LayAcross(const FSideViewGap& Gap, TFunctionRef<FTransform(const FSidePose&)> PlacePose)
{
	const FStretchedPieceSolver Solver(Gap);
	const TOptional<FStretchedShape> Shape = Solver.FindGentlestShape();
	if (!Shape || Shape->LargestStep > Gap.LargestAllowedStep + 1.e-9)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}
	const FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
	if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeTooSharp);
	}

	FBuildPlan Plan;
	Plan.Summary = Shape->Summarize();
	for (int32 Index = 0; Index < Layout.Poses.Num(); ++Index)
	{
		const FTransform Transform = PlacePose(Layout.Poses[Index]);
		Plan.Pieces.Add(FPlannedPiece{Transform, false, Index % 2 == 1});
		Plan.Summary.NoteScaleOf(Transform);
	}
	return Plan;
}
