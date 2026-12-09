#include "Geometry/SmoothBridgePlanner.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/LevelFrame.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothBridgeSolver.h"

FSlopePlan FSmoothBridgePlanner::Plan(const FBridgeRequest& Request)
{
	return Request.bBendsSideways ? PlanSideBend(Request) : PlanOverGap(Request);
}

FSlopePlan FSmoothBridgePlanner::PlanOverGap(const FBridgeRequest& Request)
{
	const FVector Direction = Request.Direction();
	const double PieceLength = Request.PieceSize.ClampedLength();

	FSideViewGap Gap;
	Gap.FoundationLength = PieceLength;
	Gap.FoundationHeight = Request.PieceSize.ClampedThickness();
	Gap.Span = FVector::DotProduct(Request.End.TopEdge - Request.Start.TopEdge, Direction);
	Gap.Drop = Request.Start.TopEdge.Z - Request.End.TopEdge.Z;
	Gap.StartTilt = FMath::DegreesToRadians(Request.Start.TiltDegrees);
	Gap.StartFaceLean = FMath::DegreesToRadians(Request.Start.FaceLeanDegrees);
	Gap.EndTilt = FMath::DegreesToRadians(Request.End.TiltDegrees);
	Gap.EndFaceLean = FMath::DegreesToRadians(Request.End.FaceLeanDegrees);
	if (Gap.Span < 1.0 || Gap.Span > FSlopeLimits::MaxLengthInFoundations * PieceLength)
	{
		return FSlopePlan::Failed(ESlopeProblem::BridgeEndNotAimed);
	}

	const FQuat Heading = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();
	const FVector& Origin = Request.Start.TopEdge;
	return LayAcross(Gap, [&Origin, &Direction, &Heading, PieceLength](const FSidePose& Pose)
	{
		return Pose.ToWorld(Origin, Direction, Heading, PieceLength);
	});
}

FSlopePlan FSmoothBridgePlanner::PlanSideBend(const FBridgeRequest& Request)
{
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const bool bEndsAreLevel = Request.Start.IsLevel() && Request.End.IsLevel()
		&& FMath::Abs(Between.Z) <= FSlopeLimits::BridgeLevelHeightTolerance;
	if (!bEndsAreLevel)
	{
		return FSlopePlan::Failed(ESlopeProblem::BridgeBendNotLevel);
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
	Gap.FoundationLength = PieceLength;
	Gap.FoundationHeight = PieceWidth;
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
		Gap.LargestAllowedStep = FMath::DegreesToRadians(FSlopeLimits::BridgeSideShiftMaxStepDegrees);
	}
	if (Gap.Span < 1.0 || Gap.Drop < 1.0 || Gap.Span > FSlopeLimits::MaxLengthInFoundations * PieceLength)
	{
		return FSlopePlan::Failed(ESlopeProblem::BridgeEndNotAimed);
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

FSlopePlan FSmoothBridgePlanner::LayAcross(const FSideViewGap& Gap, TFunctionRef<FTransform(const FSidePose&)> PlacePose)
{
	const FSmoothBridgeSolver Solver(Gap);
	const TOptional<FBridgeShape> Shape = Solver.FindGentlestShape();
	if (!Shape || Shape->LargestStep > Gap.LargestAllowedStep + 1.e-9)
	{
		return FSlopePlan::Failed(ESlopeProblem::BridgeTooSharp);
	}
	const FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
	if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
	{
		return FSlopePlan::Failed(ESlopeProblem::BridgeTooSharp);
	}

	FSlopePlan Plan;
	FShapeSummary& Summary = Plan.Summary;
	Summary.ShortestScale = TNumericLimits<double>::Max();
	Summary.LongestScale = 0.0;
	for (int32 Index = 0; Index < Layout.Poses.Num(); ++Index)
	{
		const FTransform Transform = PlacePose(Layout.Poses[Index]);
		Plan.Foundations.Add(FPlannedFoundation{Transform, false, Index % 2 == 1});
		Summary.ShortestScale = FMath::Min(Summary.ShortestScale, Transform.GetScale3D().X);
		Summary.LongestScale = FMath::Max(Summary.LongestScale, Transform.GetScale3D().X);
	}

	Summary.TiltedCount = Layout.Poses.Num();
	Summary.EaseInSteps = Shape->EaseInSteps;
	Summary.MiddleCount = Shape->MiddleCount;
	Summary.EaseOutSteps = Shape->EaseOutSteps();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestStep);
	Summary.PeakTiltDegrees = FMath::RadiansToDegrees(Shape->PeakTilt);
	return Plan;
}
