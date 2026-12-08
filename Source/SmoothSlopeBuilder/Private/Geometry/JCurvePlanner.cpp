#include "Geometry/JCurvePlanner.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/PivotTurn.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothBridgeSolver.h"
#include "Geometry/VerticalFrame.h"

FSlopePlan FJCurvePlanner::Plan(const FJCurveRequest& Request)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceThickness = Request.PieceSize.ClampedThickness();
	const int32 BendCount = FMath::Clamp(Request.BendInFoundations, 1, FSlopeLimits::MaxJCurveBendInFoundations);
	const int32 ReachCount = FMath::Clamp(Request.ReachInFoundations, BendCount, FSlopeLimits::MaxLengthInFoundations);
	const bool bClimbs = Request.Climbs();
	const double BendSize = BendCount * PieceLength;
	const double OuterEdgeHeight = FMath::Abs(Request.EndDrop) + (bClimbs ? PieceThickness : 0.0);
	const double StraightHeight = OuterEdgeHeight - Request.BendCountAlongPath() * BendSize;
	const ESlopeProblem TooShort = Request.TooShortProblem();
	if (StraightHeight < -0.5)
	{
		return FSlopePlan::Failed(TooShort);
	}

	FSideViewGap Gap;
	Gap.Span = BendSize;
	Gap.Drop = BendSize;
	Gap.FoundationLength = PieceLength;
	Gap.FoundationHeight = PieceThickness;
	Gap.EndTilt = UE_DOUBLE_HALF_PI;
	Gap.EndFaceLean = UE_DOUBLE_HALF_PI;
	Gap.LowestPeakTilt = 0.0;
	Gap.HighestPeakTilt = UE_DOUBLE_HALF_PI;

	const FSmoothBridgeSolver Solver(Gap);
	const TOptional<FBridgeShape> Shape = Solver.FindGentlestShape();
	if (!Shape)
	{
		return FSlopePlan::Failed(TooShort);
	}
	FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
	if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
	{
		return FSlopePlan::Failed(TooShort);
	}
	const int32 BendPoseCount = Layout.Poses.Num();
	const int32 StraightCount = StraightHeight < 1.0 ? 0 : FMath::CeilToInt(StraightHeight / PieceLength - 1.e-6);
	if (StraightCount > 0)
	{
		Layout.ContinueStraight(UE_DOUBLE_HALF_PI, StraightHeight / StraightCount, StraightCount, PieceThickness);
	}

	const FVector Direction = Request.Direction();
	const FQuat Heading = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();
	const FQuat HeadingAlongExit = FRotationMatrix::MakeFromX(Direction).ToQuat();
	const FVector& StartPivot = Request.StartPivot;
	const int32 FlatCount = ReachCount - BendCount;
	const double OuterEdgeZ = StartPivot.Z + (bClimbs ? -0.5 : 0.5) * PieceThickness;
	const FVector BendOrigin = FVector(StartPivot.X, StartPivot.Y, OuterEdgeZ) + Direction * ((FlatCount + 0.5) * PieceLength);
	const FVerticalFrame Frame = FVerticalFrame::Facing(BendOrigin, Direction, HeadingAlongExit, bClimbs);

	TArray<FTransform> PlacedLane;
	PlacedLane.Add(FTransform(Heading, StartPivot));
	for (int32 Index = 1; Index <= FlatCount; ++Index)
	{
		PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (Index * PieceLength)));
	}

	FSlopePlan Plan;
	FShapeSummary& Summary = Plan.Summary;
	Summary.ShortestScale = TNumericLimits<double>::Max();
	Summary.LongestScale = 0.0;
	for (const FSidePose& Pose : Layout.Poses)
	{
		const FTransform Transform = Frame.Place(Pose, PieceLength);
		PlacedLane.Add(Transform);
		Summary.ShortestScale = FMath::Min(Summary.ShortestScale, Transform.GetScale3D().X);
		Summary.LongestScale = FMath::Max(Summary.LongestScale, Transform.GetScale3D().X);
	}
	Summary.TiltedCount = Shape->PieceCount * Request.BendCountAlongPath();
	Summary.EaseInSteps = Shape->EaseInSteps;
	Summary.MiddleCount = Shape->MiddleCount;
	Summary.EaseOutSteps = Shape->EaseOutSteps();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestStep);
	Summary.PeakTiltDegrees = FMath::RadiansToDegrees(Shape->PeakTilt);

	if (Request.bBendsBackOver)
	{
		const double MirrorHeight = OuterEdgeZ + (bClimbs ? 0.5 : -0.5) * OuterEdgeHeight;
		const int32 MirroredCount = 1 + FlatCount + BendPoseCount;
		for (int32 Index = MirroredCount - 1; Index >= 0; --Index)
		{
			const FTransform Mirrored = MirroredAcrossLevelAt(PlacedLane[Index], MirrorHeight);
			PlacedLane.Add(Mirrored);
		}
	}

	const FQuat Turn = Request.TurnIntoPlace();
	for (FTransform& Transform : PlacedLane)
	{
		Transform = FPivotTurn::Apply(Transform, StartPivot, Turn);
	}
	if (Request.IsHorizontal())
	{
		FSlopeLanes::StackUp(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), Plan.Foundations);
		return Plan;
	}
	FSlopeLanes::SpreadAcross(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Request.TowardEnd()), Plan.Foundations);
	return Plan;
}

FTransform FJCurvePlanner::StartPiece(const FJCurveRequest& Request)
{
	const FTransform LevelStart(FRotator(0.0, Request.YawDegrees, 0.0), Request.StartPivot);
	return FPivotTurn::Apply(LevelStart, Request.StartPivot, Request.TurnIntoPlace());
}

FTransform FJCurvePlanner::MirroredAcrossLevelAt(const FTransform& Transform, double MirrorHeight)
{
	const FQuat Rotation = Transform.GetRotation();
	const auto ReflectedThroughLevel = [](const FVector& Vector) { return FVector(Vector.X, Vector.Y, -Vector.Z); };
	const FMatrix MirroredAxes(
		ReflectedThroughLevel(Rotation.GetAxisX()),
		-ReflectedThroughLevel(Rotation.GetAxisY()),
		ReflectedThroughLevel(Rotation.GetAxisZ()),
		FVector::ZeroVector);
	const FVector Location = Transform.GetLocation();
	const FVector MirroredLocation(Location.X, Location.Y, 2.0 * MirrorHeight - Location.Z);
	return FTransform(MirroredAxes.ToQuat(), MirroredLocation, Transform.GetScale3D());
}
