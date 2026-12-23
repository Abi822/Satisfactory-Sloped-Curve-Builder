#include "Sessions/PlacedStart.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/BuildPiece.h"
#include "Pieces/SnappedEdge.h"
#include "Pieces/SupportEdgePiece.h"

FPlacedStart FPlacedStart::TakeFrom(const AFGBuildableHologram &Hologram, const FHitResult &Aim, const FBuildPiece &Piece)
{
	const double Yaw = Hologram.GetActorRotation().Yaw;
	FPlacedStart Start;
	Start.Transform = FTransform(FLevelDirections::Heading(Yaw), Hologram.GetActorLocation());
	Start.ViewDirection = ViewDirectionOf(Aim);
	if (!Start.ViewDirection.IsZero())
	{
		Start.SideFacingAway = Piece.ExitSideToward(FLevelDirections::GridAround(Yaw), Start.ViewDirection);
	}
	return Start;
}

TOptional<FPlacedStart> FPlacedStart::OnEdgeNearAim(const FHitResult &Aim, const FBuildPiece &Piece, EStartPose Pose, const TOptional<FTransform> &VanillaWall)
{
	const TOptional<FAimedSupport> Support = Piece.IsWall() ? FAimedSupport::FromHit(Aim) : TOptional<FAimedSupport>();
	if (!Support || !Support->CanStandOnTop())
	{
		return {};
	}
	const FPieceSize &Size = Piece.GetSize();
	const double ExtentAlongEdge = Pose == EStartPose::OnEdge ? Size.ClampedLength() : Size.ClampedWidth();
	const TOptional<FSnappedEdge> Edge = FSnappedEdge::On(*Support, VanillaWall, ExtentAlongEdge, Piece);
	if (!Edge)
	{
		return {};
	}

	FPlacedStart Start;
	Start.SnappedEdge = Edge;
	Start.ViewDirection = ViewDirectionOf(Aim);
	Start.FitTo(Piece, Pose);
	return Start;
}

FVector FPlacedStart::ViewDirectionOf(const FHitResult &Aim)
{
	return FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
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
	return FTransform(FLevelDirections::Heading(FLevelDirections::YawOf(PathDirection)), StartPivot);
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

void FPlacedStart::AddLanesBeside(const FTransform &Hologram, int32 LaneCount, const FBuildPiece &Piece, TArray<FTransform> &OutWorldTransforms) const
{
	const FVector Right = FLevelDirections::RightOf(FLevelDirections::OfGridSide(Transform.Rotator().Yaw, SideFacingAway));
	for (const double LaneOffset : FLaneLayout::Offsets(LaneCount, Piece.GetSize().ClampedWidth()))
	{
		if (!FMath::IsNearlyZero(LaneOffset))
		{
			OutWorldTransforms.Add(FTransform(Hologram.GetRotation(), Hologram.GetLocation() + Right * LaneOffset));
		}
	}
}
