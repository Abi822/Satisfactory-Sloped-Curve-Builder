#include "Sessions/PlacedStart.h"

#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "Pieces/BuildPiece.h"

FPlacedStart FPlacedStart::TakeFrom(AFGBuildableHologram& Hologram, const FHitResult& Aim, const FBuildPiece& Piece)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;

	FPlacedStart Start;
	Start.Transform = FTransform(FRotator(0.0, Yaw, 0.0), HologramTransform.GetLocation());
	Start.SideFacingAway = SideFacingAwayFrom(Yaw, Aim, Piece);
	if (Hologram.IsHologramLocked())
	{
		Hologram.LockHologramPosition(false);
	}
	return Start;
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
	if (LaneCount <= 1)
	{
		return;
	}
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;
	const FVector Right = FLevelDirections::RightOf(FLevelDirections::OfGridSide(Yaw, SideFacingAwayFrom(Yaw, Aim, Piece)));
	for (const double LaneOffset : FLaneLayout::Offsets(LaneCount, Piece.GetSize().ClampedWidth()))
	{
		if (!FMath::IsNearlyZero(LaneOffset))
		{
			OutWorldTransforms.Add(FTransform(HologramTransform.GetRotation(), HologramTransform.GetLocation() + Right * LaneOffset));
		}
	}
}
