#include "Geometry/Slope/SmoothSlopePlanner.h"
#include "Algo/Reverse.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/VerticalFrame.h"
#include "Geometry/Slope/SmoothSlopeSolver.h"

FBuildPlan FSmoothSlopePlanner::Plan(const FSlopeRequest &Request)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceThickness = Request.PieceSize.ClampedThickness();
	const int32 LengthInPieces = FMath::Clamp(Request.LengthInPieces, 1, FBuildLimits::MaxLengthInPieces);
	const bool bEndsOnRamp = Request.bEndsOnRamp;
	const double EndDrop = Request.EndDrop;
	const double RampTilt = bEndsOnRamp ? FMath::DegreesToRadians(Request.RampTiltDegrees) : 0.0;
	const FVector Direction = Request.Direction();
	const FVector &StartPivot = Request.StartPivot;
	const FQuat Heading = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();

	FBuildPlan Plan;
	TArray<FTransform> PlacedLane;
	PlacedLane.Add(FTransform(Heading, StartPivot));

	const bool bIsFlatRow = !bEndsOnRamp && FMath::Abs(EndDrop) < 0.5;
	if (bIsFlatRow)
	{
		for (int32 Index = 1; Index <= LengthInPieces; ++Index)
		{
			PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (Index * PieceLength)));
		}
	}
	else
	{
		const EBuildProblem DoesNotFit = bEndsOnRamp ? EBuildProblem::RampTooSharp : EBuildProblem::TooSteep;
		const double EndEdgeDistance = bEndsOnRamp ? Request.RampEdgeDistance : (LengthInPieces - 0.5) * PieceLength;
		const double Span = EndEdgeDistance - 0.5 * PieceLength;
		if (Span < PieceLength - 1.0)
		{
			return FBuildPlan::Failed(DoesNotFit);
		}

		const bool bClimbs = EndDrop < 0.0;
		FSideViewGap Gap;
		Gap.Span = Span;
		Gap.Drop = FMath::Abs(EndDrop);
		Gap.PieceLength = PieceLength;
		Gap.PieceThickness = PieceThickness;
		Gap.HighestPeakTilt = FMath::DegreesToRadians(Request.MaxTiltDegrees);
		Gap.StartTilt = bClimbs ? -RampTilt : 0.0;
		Gap.EndTilt = bClimbs ? 0.0 : RampTilt;
		if (Gap.StartTilt < -1.e-4 || Gap.EndTilt < -1.e-4)
		{
			return FBuildPlan::Failed(EBuildProblem::RampSlopesWrongWay);
		}
		Gap.StartTilt = FMath::Max(Gap.StartTilt, 0.0);
		Gap.EndTilt = FMath::Max(Gap.EndTilt, 0.0);

		const FSmoothSlopeSolver Solver(Gap);
		const TOptional<FSlopeShape> Shape = Solver.FindGentlestShape();
		if (!Shape)
		{
			return FBuildPlan::Failed(DoesNotFit);
		}
		if (bEndsOnRamp && FMath::RadiansToDegrees(Shape->LargestStep) > FBuildLimits::MaxRampStepDegrees)
		{
			return FBuildPlan::Failed(EBuildProblem::RampTooSharp);
		}
		FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
		if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
		{
			return FBuildPlan::Failed(EBuildProblem::TooSteep);
		}

		if (bClimbs)
		{
			Algo::Reverse(Layout.Poses);
		}
		const double StartTop = Request.StartTopHeight();
		const FVector Origin = bClimbs
								   ? FVector(StartPivot.X, StartPivot.Y, StartTop - EndDrop) + Direction * EndEdgeDistance
								   : FVector(StartPivot.X, StartPivot.Y, StartTop) + Direction * (0.5 * PieceLength);
		const FVerticalFrame Frame(Origin, bClimbs ? -Direction : Direction, Heading);
		for (const FSidePose &Pose : Layout.Poses)
		{
			PlacedLane.Add(Frame.Place(Pose, PieceLength));
		}
		if (!bEndsOnRamp)
		{
			PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (LengthInPieces * PieceLength) - FVector::UpVector * EndDrop));
		}

		Plan.Summary = Shape->Summarize();
		Plan.Summary.HiddenSpare = Shape->HiddenSpare;
		if (bClimbs)
		{
			Swap(Plan.Summary.EaseInSteps, Plan.Summary.EaseOutSteps);
		}
	}

	FLaneLayout::SpreadAcross(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Direction), Plan.Pieces);
	return Plan;
}
