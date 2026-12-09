#include "Geometry/Bridge/SmoothBridgePlanner.h"

#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/LevelFrame.h"
#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/VerticalFrame.h"

FBuildPlan FSmoothBridgePlanner::Plan(const FBridgeRequest& Request)
{
	return Request.bBendsSideways ? PlanSideBend(Request) : PlanOverGap(Request);
}

FBuildPlan FSmoothBridgePlanner::PlanOverGap(const FBridgeRequest& Request)
{
	const FVector Direction = Request.Direction();
	const double PieceLength = Request.PieceSize.ClampedLength();

	FSideViewGap Gap;
	Gap.PieceLength = PieceLength;
	Gap.PieceThickness = Request.PieceSize.ClampedThickness();
	Gap.Span = FVector::DotProduct(Request.End.TopEdge - Request.Start.TopEdge, Direction);
	Gap.Drop = Request.Start.TopEdge.Z - Request.End.TopEdge.Z;
	Gap.StartTilt = FMath::DegreesToRadians(Request.Start.TiltDegrees);
	Gap.StartFaceLean = FMath::DegreesToRadians(Request.Start.FaceLeanDegrees);
	Gap.EndTilt = FMath::DegreesToRadians(Request.End.TiltDegrees);
	Gap.EndFaceLean = FMath::DegreesToRadians(Request.End.FaceLeanDegrees);
	if (Gap.Span < 1.0 || Gap.Span > FBuildLimits::MaxLengthInPieces * PieceLength)
	{
		return FBuildPlan::Failed(EBuildProblem::BridgeEndNotAimed);
	}

	const FVerticalFrame Frame(Request.Start.TopEdge, Direction, FRotator(0.0, Request.YawDegrees, 0.0).Quaternion());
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
