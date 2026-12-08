#include "Geometry/SmoothSlopePlanner.h"

#include "Algo/Reverse.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothSlopeSolver.h"

FSlopePlan FSmoothSlopePlanner::Plan(const FSlopeRequest& Request)
{
	const double FoundationLength = Request.Foundation.ClampedSize();
	const double FoundationHeight = Request.Foundation.ClampedHeight();
	const int32 LengthInFoundations = FMath::Clamp(Request.LengthInFoundations, 1, FSlopeLimits::MaxLengthInFoundations);
	const bool bEndsOnRamp = Request.bEndsOnRamp;
	const double EndDrop = Request.EndDrop;
	const double RampTilt = bEndsOnRamp ? FMath::DegreesToRadians(Request.RampTiltDegrees) : 0.0;
	const FVector Direction = Request.Direction();
	const FVector& StartPivot = Request.StartPivot;
	const FQuat Heading = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();

	FSlopePlan Plan;
	TArray<FTransform> PlacedLane;
	PlacedLane.Add(FTransform(Heading, StartPivot));

	const bool bIsFlatRow = !bEndsOnRamp && FMath::Abs(EndDrop) < 0.5;
	if (bIsFlatRow)
	{
		for (int32 Index = 1; Index <= LengthInFoundations; ++Index)
		{
			PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (Index * FoundationLength)));
		}
	}
	else
	{
		const ESlopeProblem DoesNotFit = bEndsOnRamp ? ESlopeProblem::RampTooSharp : ESlopeProblem::TooSteep;
		const double EndEdgeDistance = bEndsOnRamp ? Request.RampEdgeDistance : (LengthInFoundations - 0.5) * FoundationLength;
		const double Span = EndEdgeDistance - 0.5 * FoundationLength;
		if (Span < FoundationLength - 1.0)
		{
			return FSlopePlan::Failed(DoesNotFit);
		}

		const bool bClimbs = EndDrop < 0.0;
		FSideViewGap Gap;
		Gap.Span = Span;
		Gap.Drop = FMath::Abs(EndDrop);
		Gap.FoundationLength = FoundationLength;
		Gap.FoundationHeight = FoundationHeight;
		Gap.StartTilt = bClimbs ? -RampTilt : 0.0;
		Gap.EndTilt = bClimbs ? 0.0 : RampTilt;
		if (Gap.StartTilt < -1.e-4 || Gap.EndTilt < -1.e-4)
		{
			return FSlopePlan::Failed(ESlopeProblem::RampSlopesWrongWay);
		}
		Gap.StartTilt = FMath::Max(Gap.StartTilt, 0.0);
		Gap.EndTilt = FMath::Max(Gap.EndTilt, 0.0);

		const FSmoothSlopeSolver Solver(Gap);
		const TOptional<FSlopeShape> Shape = Solver.FindGentlestShape();
		if (!Shape)
		{
			return FSlopePlan::Failed(DoesNotFit);
		}
		if (bEndsOnRamp && FMath::RadiansToDegrees(Shape->LargestStep) > FSlopeLimits::MaxRampStepDegrees)
		{
			return FSlopePlan::Failed(ESlopeProblem::RampTooSharp);
		}
		FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
		if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
		{
			return FSlopePlan::Failed(ESlopeProblem::TooSteep);
		}

		if (bClimbs)
		{
			Algo::Reverse(Layout.Poses);
		}
		const double StartTop = StartPivot.Z + 0.5 * FoundationHeight;
		const FVector Origin = bClimbs
			? FVector(StartPivot.X, StartPivot.Y, StartTop - EndDrop) + Direction * EndEdgeDistance
			: FVector(StartPivot.X, StartPivot.Y, StartTop) + Direction * (0.5 * FoundationLength);
		const FVector Along = bClimbs ? -Direction : Direction;
		for (const FSidePose& Pose : Layout.Poses)
		{
			PlacedLane.Add(Pose.ToWorld(Origin, Along, Heading, FoundationLength));
		}
		if (!bEndsOnRamp)
		{
			PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (LengthInFoundations * FoundationLength) - FVector::UpVector * EndDrop));
		}

		FShapeSummary& Summary = Plan.Summary;
		Summary.TiltedCount = Shape->PieceCount;
		Summary.EaseInSteps = bClimbs ? Shape->EaseOutSteps() : Shape->EaseInSteps;
		Summary.MiddleCount = Shape->MiddleCount;
		Summary.EaseOutSteps = bClimbs ? Shape->EaseInSteps : Shape->EaseOutSteps();
		Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestStep);
		Summary.PeakTiltDegrees = FMath::RadiansToDegrees(Shape->PeakTilt);
		Summary.HiddenSpare = Shape->HiddenSpare;
	}

	const FVector Right = FLevelDirections::RightOf(Direction);
	const FSlopeLanes::FLaneOffsets LaneOffsets = FSlopeLanes::Offsets(Request.LaneCount, Request.Foundation.Size);
	const int32 PlacedLaneIndex = FSlopeLanes::PlacedLaneIndex(Request.LaneCount);
	Plan.Foundations.Reserve(PlacedLane.Num() * LaneOffsets.Num());
	for (int32 Lane = 0; Lane < LaneOffsets.Num(); ++Lane)
	{
		for (int32 Index = 0; Index < PlacedLane.Num(); ++Index)
		{
			FTransform Transform = PlacedLane[Index];
			Transform.AddToTranslation(Right * LaneOffsets[Lane]);
			Plan.Foundations.Add(FPlannedFoundation{Transform, Lane == PlacedLaneIndex && Index == 0});
		}
	}
	return Plan;
}
