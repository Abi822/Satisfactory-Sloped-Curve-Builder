#include "Geometry/Curve/CurvePlanner.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/VerticalFrame.h"

FBuildPlan FCurvePlanner::Plan(const FCurveRequest &Request)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceThickness = Request.PieceSize.ClampedThickness();
	const int32 BendCount = FMath::Clamp(Request.BendInPieces, 1, FBuildLimits::MaxBendInPieces);
	const int32 ReachCount = FMath::Clamp(Request.ReachInPieces, BendCount, FBuildLimits::MaxLengthInPieces);
	const bool bClimbs = Request.Climbs();
	const double BendSize = BendCount * PieceLength;
	const double OuterEdgeHeight = FMath::Abs(Request.EndDrop) + (bClimbs ? PieceThickness : 0.0);
	const double StraightHeight = OuterEdgeHeight - Request.BendCountAlongPath() * BendSize;
	const EBuildProblem TooShort = Request.TooShortProblem();
	if (StraightHeight < -0.5)
	{
		return FBuildPlan::Failed(TooShort);
	}

	FSideViewGap Gap;
	Gap.Span = BendSize;
	Gap.Drop = BendSize;
	Gap.PieceLength = PieceLength;
	Gap.PieceThickness = PieceThickness;
	Gap.EndTilt = UE_DOUBLE_HALF_PI;
	Gap.EndFaceLean = UE_DOUBLE_HALF_PI;
	Gap.LowestPeakTilt = 0.0;
	Gap.HighestPeakTilt = UE_DOUBLE_HALF_PI;

	const FStretchedPieceSolver Solver(Gap);
	const TOptional<FStretchedShape> Shape = Solver.FindGentlestShape();
	if (!Shape)
	{
		return FBuildPlan::Failed(TooShort);
	}
	FSideLayout Layout = Solver.ProfileOf(*Shape).Lay();
	if (!Layout.LandsOn(Gap.EndPoint(), 1.0))
	{
		return FBuildPlan::Failed(TooShort);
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
	const FVector &StartPivot = Request.StartPivot;
	const int32 FlatCount = ReachCount - BendCount;
	const double OuterEdgeZ = StartPivot.Z + (bClimbs ? -0.5 : 0.5) * PieceThickness;
	const FVector BendOrigin = FVector(StartPivot.X, StartPivot.Y, OuterEdgeZ) + Direction * ((FlatCount + 0.5) * PieceLength);
	const FVerticalFrame Frame(BendOrigin, Direction, HeadingAlongExit, bClimbs);

	TArray<FTransform> PlacedLane;
	PlacedLane.Add(FTransform(Heading, StartPivot));
	for (int32 Index = 1; Index <= FlatCount; ++Index)
	{
		PlacedLane.Add(FTransform(Heading, StartPivot + Direction * (Index * PieceLength)));
	}

	FBuildPlan Plan;
	Plan.Summary = Shape->Summarize();
	Plan.Summary.TiltedCount *= Request.BendCountAlongPath();
	for (const FSidePose &Pose : Layout.Poses)
	{
		const FTransform Transform = Frame.Place(Pose, PieceLength);
		PlacedLane.Add(Transform);
		Plan.Summary.NoteScaleOf(Transform);
	}

	if (Request.bBendsBackOver)
	{
		const double MirrorHeight = OuterEdgeZ + (bClimbs ? 0.5 : -0.5) * OuterEdgeHeight;
		const int32 MirroredCount = 1 + FlatCount + BendPoseCount;
		for (int32 Index = MirroredCount - 1; Index >= 0; --Index)
		{
			PlacedLane.Add(MirroredAcrossLevelAt(PlacedLane[Index], MirrorHeight));
		}
	}

	for (FTransform &Transform : PlacedLane)
	{
		Transform = TurnedIntoPlace(Transform, Request);
	}
	if (Request.IsHorizontal())
	{
		FLaneLayout::StackUp(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), Plan.Pieces);
		return Plan;
	}
	FLaneLayout::SpreadAcross(PlacedLane, Request.LaneCount, Request.PieceSize.ClampedWidth(), FLevelDirections::RightOf(Request.TowardEnd()), Plan.Pieces);
	return Plan;
}

FTransform FCurvePlanner::StartPiece(const FCurveRequest &Request)
{
	return TurnedIntoPlace(FTransform(FRotator(0.0, Request.YawDegrees, 0.0), Request.StartPivot), Request);
}

FTransform FCurvePlanner::TurnedIntoPlace(const FTransform &Transform, const FCurveRequest &Request)
{
	const FQuat Turn = Request.TurnIntoPlace();
	const FVector &Pivot = Request.StartPivot;
	return FTransform(Turn * Transform.GetRotation(), Pivot + Turn.RotateVector(Transform.GetLocation() - Pivot), Transform.GetScale3D());
}

FTransform FCurvePlanner::MirroredAcrossLevelAt(const FTransform &Transform, double MirrorHeight)
{
	const FQuat Rotation = Transform.GetRotation();
	const auto ReflectedThroughLevel = [](const FVector &Vector)
	{ return FVector(Vector.X, Vector.Y, -Vector.Z); };
	const FMatrix MirroredAxes(
		ReflectedThroughLevel(Rotation.GetAxisX()),
		-ReflectedThroughLevel(Rotation.GetAxisY()),
		ReflectedThroughLevel(Rotation.GetAxisZ()),
		FVector::ZeroVector);
	const FVector Location = Transform.GetLocation();
	const FVector MirroredLocation(Location.X, Location.Y, 2.0 * MirrorHeight - Location.Z);
	return FTransform(MirroredAxes.ToQuat(), MirroredLocation, Transform.GetScale3D());
}
