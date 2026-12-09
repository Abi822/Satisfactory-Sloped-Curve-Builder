#include "Sessions/PlacedStart.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/BuildPiece.h"
#include "Pieces/SnappedEdge.h"
#include "Pieces/SupportEdgePiece.h"

FPlacedStart FPlacedStart::TakeFrom(AFGBuildableHologram &Hologram, const FHitResult &Aim, const FBuildPiece &Piece)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;

	FPlacedStart Start;
	Start.Transform = FTransform(FRotator(0.0, Yaw, 0.0), HologramTransform.GetLocation());
	Start.SideFacingAway = SideFacingAwayFrom(Yaw, Aim, Piece);
	return Start;
}

TOptional<FPlacedStart> FPlacedStart::OnSupportEdgeNearAim(const FHitResult &Aim, const FBuildPiece &Piece, EStartPose Pose, const TOptional<FTransform> &VanillaWall)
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
	const FPieceSize &Size = Piece.GetSize();
	const TOptional<FSnappedEdge> Snapped = FSnappedEdge::On(*Support, VanillaWall, Pose == EStartPose::OnEdge ? Size.ClampedLength() : Size.ClampedWidth(), Piece);
	if (!Snapped)
	{
		return {};
	}

	FPlacedStart Start;
	Start.SnappedEdge = Snapped;
	Start.ViewDirection = FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
	Start.Transform = OnEdge(*Snapped, Start.ViewDirection, Piece, Pose);
	Start.bLeavesFixedSide = true;
	return Start;
}

FTransform FPlacedStart::OnEdge(const FSnappedEdge &Edge, const FVector &ViewDirection, const FBuildPiece &Piece, EStartPose Pose)
{
	FVector PathDirection = Edge.Outward;
	if (Pose == EStartPose::OnEdge)
	{
		const FVector AlongEdge = FLevelDirections::RightOf(Edge.Outward);
		PathDirection = FVector::DotProduct(ViewDirection, AlongEdge) >= 0.0 ? AlongEdge : -AlongEdge;
	}
	const FVector StartPivot = Edge.CentreOfPiece(Pose, Piece.GetSize()) - FVector::UpVector * Piece.StartLift(Pose);
	return FTransform(FRotator(0.0, FLevelDirections::YawOf(PathDirection), 0.0), StartPivot);
}

void FPlacedStart::MoveBy(const FVector &Offset)
{
	Transform.AddToTranslation(Offset);
	if (SnappedEdge)
	{
		SnappedEdge = SnappedEdge->MovedBy(Offset);
	}
}

FTransform FPlacedStart::StandingOnEdge(const FBuildPiece &Piece) const
{
	return SnappedEdge ? FSupportEdgePiece::StandingUp(*SnappedEdge, Piece.GetSize()) : Transform;
}

void FPlacedStart::FitTo(const FBuildPiece &Piece, EStartPose Pose)
{
	if (SnappedEdge)
	{
		Transform = OnEdge(*SnappedEdge, ViewDirection, Piece, Pose);
	}
}

FVector FPlacedStart::LaneRight() const
{
	return FLevelDirections::RightOf(FLevelDirections::OfGridSide(Transform.Rotator().Yaw, SideFacingAway));
}

int32 FPlacedStart::SideFacingAwayFrom(double YawDegrees, const FHitResult &Aim, const FBuildPiece &Piece)
{
	const FVector ViewDirection = FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
	if (ViewDirection.IsZero())
	{
		return 0;
	}
	return Piece.ExitSideToward(FLevelDirections::GridAround(YawDegrees), ViewDirection);
}

void FPlacedStart::CollectLanesBeside(const AFGBuildableHologram &Hologram, const FHitResult &Aim, int32 LaneCount, const FBuildPiece &Piece, TArray<FTransform> &OutWorldTransforms)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;
	const FVector Right = FLevelDirections::RightOf(FLevelDirections::OfGridSide(Yaw, SideFacingAwayFrom(Yaw, Aim, Piece)));
	CollectLanesBeside(HologramTransform, Right, LaneCount, Piece, OutWorldTransforms);
}

void FPlacedStart::CollectLanesBeside(const FTransform &PlacedTransform, const FVector &Right, int32 LaneCount, const FBuildPiece &Piece, TArray<FTransform> &OutWorldTransforms)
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
