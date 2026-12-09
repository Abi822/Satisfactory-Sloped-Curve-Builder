#include "Sessions/PlacedStart.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/BuildPiece.h"
#include "Pieces/SnappedEdge.h"

FPlacedStart FPlacedStart::TakeFrom(AFGBuildableHologram& Hologram, const FHitResult& Aim, const FBuildPiece& Piece)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;

	FPlacedStart Start;
	Start.Transform = FTransform(FRotator(0.0, Yaw, 0.0), HologramTransform.GetLocation());
	Start.SideFacingAway = SideFacingAwayFrom(Yaw, Aim, Piece);
	return Start;
}

TOptional<FPlacedStart> FPlacedStart::OnSupportEdgeNearAim(const FHitResult& Aim, const FBuildPiece& Piece, EStartPose Pose, const TOptional<FTransform>& VanillaWall)
{
	if (!Piece.SnapsToFoundationEdges())
	{
		return {};
	}
	const TOptional<FAimedSupport> Support = FAimedSupport::FromHit(Aim);
	if (!Support || (Support->IsRamp() && !Support->IsAimedAtTop()))
	{
		return {};
	}
	const FPieceSize& Size = Piece.GetSize();
	const bool bRunsAlongEdge = Pose == EStartPose::OnEdge;
	const double ExtentAlongEdge = bRunsAlongEdge ? Size.ClampedLength() : Size.ClampedWidth();
	const TOptional<FSnappedEdge> Snapped = FSnappedEdge::On(*Support, VanillaWall, ExtentAlongEdge, Piece.GetGridStep(), Size.ClampedThickness());
	if (!Snapped)
	{
		return {};
	}

	const FVector& Outward = Snapped->Outward;
	const FVector& EdgeSpot = Snapped->Edge.TopEdge;
	const FVector UnderUprightPiece = EdgeSpot - Outward * Snapped->UprightInset;
	FVector PathDirection = Outward;
	FVector PieceCentre = EdgeSpot + Outward * (0.5 * Size.ClampedLength()) - FVector::UpVector * (0.5 * Size.ClampedThickness());
	if (Pose == EStartPose::Upright)
	{
		PieceCentre = UnderUprightPiece + FVector::UpVector * (0.5 * Size.ClampedLength());
	}
	if (bRunsAlongEdge)
	{
		const FVector AlongEdge = FLevelDirections::RightOf(Outward);
		const FVector ViewDirection = FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
		PathDirection = FVector::DotProduct(ViewDirection, AlongEdge) >= 0.0 ? AlongEdge : -AlongEdge;
		PieceCentre = UnderUprightPiece + FVector::UpVector * (0.5 * Size.ClampedWidth());
	}

	FPlacedStart Start;
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(PathDirection.Y, PathDirection.X));
	Start.Transform = FTransform(FRotator(0.0, Yaw, 0.0), PieceCentre - FVector::UpVector * Piece.StartLift(Pose));
	Start.bLeavesFixedSide = true;
	return Start;
}

FVector FPlacedStart::LaneRight() const
{
	return FLevelDirections::RightOf(FLevelDirections::OfGridSide(Transform.Rotator().Yaw, SideFacingAway));
}

int32 FPlacedStart::SideFacingAwayFrom(double YawDegrees, const FHitResult& Aim, const FBuildPiece& Piece)
{
	const FVector ViewDirection = FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
	if (ViewDirection.IsZero())
	{
		return 0;
	}
	return Piece.ExitSideToward(FLevelDirections::GridAround(YawDegrees), ViewDirection);
}

void FPlacedStart::CollectLanesBeside(const AFGBuildableHologram& Hologram, const FHitResult& Aim, int32 LaneCount, const FBuildPiece& Piece, TArray<FTransform>& OutWorldTransforms)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;
	const FVector Right = FLevelDirections::RightOf(FLevelDirections::OfGridSide(Yaw, SideFacingAwayFrom(Yaw, Aim, Piece)));
	CollectLanesBeside(HologramTransform, Right, LaneCount, Piece, OutWorldTransforms);
}

void FPlacedStart::CollectLanesBeside(const FTransform& PlacedTransform, const FVector& Right, int32 LaneCount, const FBuildPiece& Piece, TArray<FTransform>& OutWorldTransforms)
{
	if (LaneCount <= 1)
	{
		return;
	}
	for (const double LaneOffset : FLaneLayout::Offsets(LaneCount, Piece.GetSize().ClampedWidth()))
	{
		if (!FMath::IsNearlyZero(LaneOffset))
		{
			OutWorldTransforms.Add(FTransform(PlacedTransform.GetRotation(), PlacedTransform.GetLocation() + Right * LaneOffset));
		}
	}
}
