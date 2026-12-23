#include "Geometry/Curve/CurvePlanner.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/SideShape.h"
#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/VerticalFrame.h"

namespace CurveLimits
{
	constexpr double MissingHeightTolerance = 0.5;
	constexpr double ShortestStraight = 1.0;
}

FBuildPlan FCurvePlanner::Plan(const FCurveRequest &Request)
{
	FCurveRequest Clamped = Request;
	Clamped.BendInPieces = FMath::Clamp(Request.BendInPieces, 1, FBuildLimits::MaxBendInPieces);
	Clamped.ReachInPieces = FMath::Clamp(Request.ReachInPieces, Clamped.BendInPieces, FBuildLimits::MaxLengthInPieces);

	const FSideViewGap Gap = BendGap(Clamped);
	const double StraightHeight = OuterEdgeHeight(Clamped) - Clamped.BendCountAlongPath() * Gap.Drop;
	if (StraightHeight < -CurveLimits::MissingHeightTolerance)
	{
		return FBuildPlan::Failed(Clamped.TooShortProblem());
	}
	const TOptional<FSideShape> Bend = FStretchedPieceSolver(Gap).FindLandingShape();
	if (!Bend)
	{
		return FBuildPlan::Failed(Clamped.TooShortProblem());
	}

	FBuildPlan Plan;
	Plan.Summary = Bend->Summary;
	Plan.Summary.TiltedCount *= Clamped.BendCountAlongPath();
	const TArray<FTransform> PlacedLane = PlaceLane(Clamped, Bend->LayOver(Gap), StraightHeight);
	const double LaneWidth = Clamped.PieceSize.ClampedWidth();
	if (Clamped.IsHorizontal())
	{
		FLaneLayout::StackUp(PlacedLane, Clamped.LaneCount, LaneWidth, Plan);
	}
	else
	{
		FLaneLayout::SpreadAcross(PlacedLane, Clamped.LaneCount, LaneWidth, FLevelDirections::RightOf(Clamped.TowardEnd()), Plan);
	}
	return Plan;
}

FSideViewGap FCurvePlanner::BendGap(const FCurveRequest &Request)
{
	FSideViewGap Gap;
	Gap.PieceLength = Request.PieceSize.ClampedLength();
	Gap.PieceThickness = Request.PieceSize.ClampedThickness();
	Gap.Span = Request.BendInPieces * Gap.PieceLength;
	Gap.Drop = Gap.Span;
	Gap.EndInQuarterTurn();
	return Gap;
}

double FCurvePlanner::OuterEdgeHeight(const FCurveRequest &Request)
{
	return FMath::Abs(Request.EndDrop) + (Request.Climbs() ? Request.PieceSize.ClampedThickness() : 0.0);
}

TArray<FTransform> FCurvePlanner::PlaceLane(const FCurveRequest &Request, FSideLayout Layout, double StraightHeight)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceThickness = Request.PieceSize.ClampedThickness();
	const FVector Direction = Request.Direction();
	const int32 FlatCount = Request.ReachInPieces - Request.BendInPieces + 1;
	TArray<FTransform> PlacedLane = FLaneLayout::LevelRow(Request.StartTransform(), Direction, PieceLength, FlatCount);

	const int32 MirroredCount = FlatCount + Layout.Poses.Num();
	if (StraightHeight >= CurveLimits::ShortestStraight)
	{
		const int32 StraightCount = FMath::CeilToInt(StraightHeight / PieceLength - 1.e-6);
		Layout.ContinueStraight(UE_DOUBLE_HALF_PI, StraightHeight / StraightCount, StraightCount, PieceThickness);
	}

	const bool bClimbs = Request.Climbs();
	const double UpSign = bClimbs ? 1.0 : -1.0;
	FVector BendOrigin = Request.StartPivot + Direction * ((FlatCount - 0.5) * PieceLength);
	BendOrigin.Z -= UpSign * 0.5 * PieceThickness;
	const FVerticalFrame Frame(BendOrigin, Direction, FRotationMatrix::MakeFromX(Direction).ToQuat(), bClimbs);
	for (const FSidePose &Pose : Layout.Poses)
	{
		PlacedLane.Add(Frame.Place(Pose, PieceLength));
	}

	if (Request.bBendsBackOver)
	{
		const double MirrorHeight = BendOrigin.Z + UpSign * 0.5 * OuterEdgeHeight(Request);
		for (int32 Index = MirroredCount - 1; Index >= 0; --Index)
		{
			PlacedLane.Add(MirroredAcrossLevelAt(PlacedLane[Index], MirrorHeight));
		}
	}
	for (FTransform &Transform : PlacedLane)
	{
		Transform = TurnedIntoPlace(Transform, Request);
	}
	return PlacedLane;
}

FTransform FCurvePlanner::StartPiece(const FCurveRequest &Request)
{
	return TurnedIntoPlace(Request.StartTransform(), Request);
}

FTransform FCurvePlanner::TurnedIntoPlace(const FTransform &Transform, const FCurveRequest &Request)
{
	const FQuat Turn = Request.TurnIntoPlace();
	const FVector &Pivot = Request.StartPivot;
	return FTransform(Turn * Transform.GetRotation(), Pivot + Turn.RotateVector(Transform.GetLocation() - Pivot), Transform.GetScale3D());
}

FTransform FCurvePlanner::MirroredAcrossLevelAt(const FTransform &Transform, double MirrorHeight)
{
	const FVector Mirror(1.0, 1.0, -1.0);
	const FQuat Rotation = Transform.GetRotation();
	const FMatrix MirroredAxes(Rotation.GetAxisX() * Mirror, -Rotation.GetAxisY() * Mirror, Rotation.GetAxisZ() * Mirror, FVector::ZeroVector);
	const FVector Location = Transform.GetLocation();
	const FVector MirroredLocation(Location.X, Location.Y, 2.0 * MirrorHeight - Location.Z);
	return FTransform(MirroredAxes.ToQuat(), MirroredLocation, Transform.GetScale3D());
}
