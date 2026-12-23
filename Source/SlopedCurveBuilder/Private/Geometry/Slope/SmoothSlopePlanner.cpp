#include "Geometry/Slope/SmoothSlopePlanner.h"
#include "Algo/Reverse.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/VerticalFrame.h"
#include "Geometry/Slope/SmoothSlopeSolver.h"

namespace SmoothSlopeLimits
{
	constexpr double SpanTolerance = 1.0;
	constexpr double WrongWayTilt = 1.e-4;
}

FBuildPlan FSmoothSlopePlanner::Plan(const FSlopeRequest &Request)
{
	FSlopeRequest Clamped = Request;
	Clamped.LengthInPieces = FMath::Clamp(Request.LengthInPieces, 1, FBuildLimits::MaxLengthInPieces);
	return Clamped.IsLevelRow() ? PlanLevelRow(Clamped) : PlanSlope(Clamped);
}

FBuildPlan FSmoothSlopePlanner::PlanLevelRow(const FSlopeRequest &Request)
{
	FBuildPlan Plan;
	SpreadLanes(Request, FLaneLayout::LevelRow(Request.StartTransform(), Request.Direction(), Request.PieceSize.ClampedLength(), Request.LengthInPieces + 1), Plan);
	return Plan;
}

FBuildPlan FSmoothSlopePlanner::PlanSlope(const FSlopeRequest &Request)
{
	const EBuildProblem DoesNotFit = Request.bEndsOnRamp ? EBuildProblem::RampTooSharp : EBuildProblem::TooSteep;
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double Span = Request.EndEdgeDistance() - 0.5 * PieceLength;
	if (Span < PieceLength - SmoothSlopeLimits::SpanTolerance)
	{
		return FBuildPlan::Failed(DoesNotFit);
	}

	const FSideViewGap Gap = GapOver(Request, Span);
	if (FMath::Min(Gap.StartTilt, Gap.EndTilt) < -SmoothSlopeLimits::WrongWayTilt)
	{
		return FBuildPlan::Failed(EBuildProblem::RampSlopesWrongWay);
	}

	const FSmoothSlopeSolver Solver(Gap);
	const TOptional<FSlopeShape> Shape = Solver.FindGentlestShape();
	if (!Shape)
	{
		return FBuildPlan::Failed(DoesNotFit);
	}
	if (Request.bEndsOnRamp && FMath::RadiansToDegrees(Shape->LargestStep) > FBuildLimits::MaxRampStepDegrees)
	{
		return FBuildPlan::Failed(EBuildProblem::RampTooSharp);
	}
	const FSideLayout Layout = Solver.LayOut(*Shape);
	if (!Layout.LandsOn(Gap.EndPoint()))
	{
		return FBuildPlan::Failed(EBuildProblem::TooSteep);
	}

	FBuildPlan Plan;
	Plan.Summary = Shape->Summarize();
	Plan.Summary.HiddenSpare = Shape->HiddenSpare;
	if (Request.Climbs())
	{
		Swap(Plan.Summary.EaseInSteps, Plan.Summary.EaseOutSteps);
	}
	SpreadLanes(Request, PlaceLane(Request, Layout), Plan);
	return Plan;
}

FSideViewGap FSmoothSlopePlanner::GapOver(const FSlopeRequest &Request, double Span)
{
	const double RampTilt = Request.bEndsOnRamp ? FMath::DegreesToRadians(Request.RampTiltDegrees) : 0.0;
	FSideViewGap Gap;
	Gap.Span = Span;
	Gap.Drop = FMath::Abs(Request.EndDrop);
	Gap.PieceLength = Request.PieceSize.ClampedLength();
	Gap.PieceThickness = Request.PieceSize.ClampedThickness();
	Gap.HighestPeakTilt = FMath::DegreesToRadians(Request.MaxTiltDegrees);
	if (Request.Climbs())
	{
		Gap.StartTilt = -RampTilt;
	}
	else
	{
		Gap.EndTilt = RampTilt;
	}
	return Gap;
}

TArray<FTransform> FSmoothSlopePlanner::PlaceLane(const FSlopeRequest &Request, FSideLayout Layout)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const FVector Direction = Request.Direction();
	const FTransform StartTransform = Request.StartTransform();
	const FVector StartTop(Request.StartPivot.X, Request.StartPivot.Y, Request.StartTopHeight());

	FVector Origin = StartTop + Direction * (0.5 * PieceLength);
	FVector DownhillDirection = Direction;
	if (Request.Climbs())
	{
		Algo::Reverse(Layout.Poses);
		Origin = StartTop - FVector::UpVector * Request.EndDrop + Direction * Request.EndEdgeDistance();
		DownhillDirection = -Direction;
	}

	const FVerticalFrame Frame(Origin, DownhillDirection, StartTransform.GetRotation());
	TArray<FTransform> PlacedLane;
	PlacedLane.Add(StartTransform);
	for (const FSidePose &Pose : Layout.Poses)
	{
		PlacedLane.Add(Frame.Place(Pose, PieceLength));
	}
	if (!Request.bEndsOnRamp)
	{
		const FVector EndPivot = Request.StartPivot + Direction * (Request.LengthInPieces * PieceLength) - FVector::UpVector * Request.EndDrop;
		PlacedLane.Add(FTransform(StartTransform.GetRotation(), EndPivot));
	}
	return PlacedLane;
}

void FSmoothSlopePlanner::SpreadLanes(const FSlopeRequest &Request, TConstArrayView<FTransform> PlacedLane, FBuildPlan &OutPlan)
{
	FLaneLayout::SpreadAcross(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Request.Direction()), OutPlan);
}
