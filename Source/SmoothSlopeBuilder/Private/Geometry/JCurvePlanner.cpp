#include "Geometry/JCurvePlanner.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothBridgeSolver.h"
#include "Geometry/VerticalFrame.h"

FSlopePlan FJCurvePlanner::Plan(const FJCurveRequest& Request)
{
	const double FoundationLength = Request.Foundation.ClampedSize();
	const double FoundationHeight = Request.Foundation.ClampedHeight();
	const int32 BendCount = FMath::Clamp(Request.BendInFoundations, 1, FSlopeLimits::MaxJCurveBendInFoundations);
	const int32 ReachCount = FMath::Clamp(Request.ReachInFoundations, BendCount, FSlopeLimits::MaxLengthInFoundations);
	const bool bClimbs = Request.Climbs();
	const double BendSize = BendCount * FoundationLength;
	const double OuterEdgeHeight = FMath::Abs(Request.EndDrop) + (bClimbs ? FoundationHeight : 0.0);
	const double StraightHeight = OuterEdgeHeight - BendSize;
	if (StraightHeight < -0.5)
	{
		return FSlopePlan::Failed(ESlopeProblem::JCurveTooShort);
	}

	FSideViewGap Gap;
	Gap.Span = BendSize;
	Gap.Drop = BendSize;
	Gap.FoundationLength = FoundationLength;
	Gap.FoundationHeight = FoundationHeight;
	Gap.EndTilt = UE_DOUBLE_HALF_PI;
	Gap.EndFaceLean = UE_DOUBLE_HALF_PI;
	Gap.LowestPeakTilt = 0.0;
	Gap.HighestPeakTilt = UE_DOUBLE_HALF_PI;

	const FSmoothBridgeSolver Solver(Gap);
	const TOptional<FBridgeShape> Shape = Solver.FindGentlestShape();
	if (!Shape)
	{
		return FSlopePlan::Failed(ESlopeProblem::JCurveTooShort);
	}
	FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
	if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
	{
		return FSlopePlan::Failed(ESlopeProblem::JCurveTooShort);
	}
	const int32 StraightCount = StraightHeight < 1.0 ? 0 : FMath::CeilToInt(StraightHeight / FoundationLength - 1.e-6);
	if (StraightCount > 0)
	{
		Layout.ContinueStraight(UE_DOUBLE_HALF_PI, StraightHeight / StraightCount, StraightCount, FoundationHeight);
	}

	const FVector Direction = Request.Direction();
	const FQuat Heading = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();
	const FQuat HeadingAlongExit = FRotationMatrix::MakeFromX(Direction).ToQuat();
	const FVector& StartPivot = Request.StartPivot;
	const int32 FlatCount = ReachCount - BendCount;
	const double OuterEdgeZ = StartPivot.Z + (bClimbs ? -0.5 : 0.5) * FoundationHeight;
	const FVector BendOrigin = FVector(StartPivot.X, StartPivot.Y, OuterEdgeZ) + Direction * ((FlatCount + 0.5) * FoundationLength);
	const FVerticalFrame Frame = FVerticalFrame::Facing(BendOrigin, Direction, HeadingAlongExit, bClimbs);

	TArray<FTransform> PlacedLane;
	PlacedLane.Add(FTransform(Heading, StartPivot));
	for (int32 Index = 1; Index <= FlatCount; ++Index)
	{
		PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (Index * FoundationLength)));
	}

	FSlopePlan Plan;
	FShapeSummary& Summary = Plan.Summary;
	Summary.ShortestScale = TNumericLimits<double>::Max();
	Summary.LongestScale = 0.0;
	for (const FSidePose& Pose : Layout.Poses)
	{
		const FTransform Transform = Frame.Place(Pose, FoundationLength);
		PlacedLane.Add(Transform);
		Summary.ShortestScale = FMath::Min(Summary.ShortestScale, Transform.GetScale3D().X);
		Summary.LongestScale = FMath::Max(Summary.LongestScale, Transform.GetScale3D().X);
	}
	Summary.TiltedCount = Shape->PieceCount;
	Summary.EaseInSteps = Shape->EaseInSteps;
	Summary.MiddleCount = Shape->MiddleCount;
	Summary.EaseOutSteps = Shape->EaseOutSteps();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestStep);
	Summary.PeakTiltDegrees = FMath::RadiansToDegrees(Shape->PeakTilt);

	FSlopeLanes::SpreadAcross(PlacedLane, Request.LaneCount, Request.Foundation.Size, FLevelDirections::RightOf(Direction), Plan.Foundations);
	return Plan;
}
