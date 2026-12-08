#include "Placement/PlacedStart.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLanes.h"
#include "Hologram/FGBuildableHologram.h"

FPlacedStart FPlacedStart::TakeFrom(AFGBuildableHologram& Hologram, const FHitResult& Aim)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;

	FPlacedStart Start;
	Start.Transform = FTransform(FRotator(0.0, Yaw, 0.0), HologramTransform.GetLocation());
	Start.SideFacingAway = SideFacingAwayFrom(Yaw, Aim);
	if (Hologram.IsHologramLocked())
	{
		Hologram.LockHologramPosition(false);
	}
	return Start;
}

int32 FPlacedStart::SideFacingAwayFrom(double YawDegrees, const FHitResult& Aim)
{
	const FVector ViewDirection = FLevelDirections::LevelPart(Aim.TraceEnd - Aim.TraceStart);
	if (ViewDirection.IsZero())
	{
		return 0;
	}
	return FLevelDirections::IndexOfMostAligned(FLevelDirections::GridAround(YawDegrees), ViewDirection);
}

void FPlacedStart::CollectLanesBeside(const AFGBuildableHologram& Hologram, const FHitResult& Aim, int32 LaneCount, double FoundationSize, TArray<FTransform>& OutWorldTransforms)
{
	if (LaneCount <= 1)
	{
		return;
	}
	const FTransform HologramTransform = Hologram.GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;
	const FVector Right = FLevelDirections::RightOf(FLevelDirections::OfGridSide(Yaw, SideFacingAwayFrom(Yaw, Aim)));
	for (const double LaneOffset : FSlopeLanes::Offsets(LaneCount, FoundationSize))
	{
		if (!FMath::IsNearlyZero(LaneOffset))
		{
			OutWorldTransforms.Add(FTransform(HologramTransform.GetRotation(), HologramTransform.GetLocation() + Right * LaneOffset));
		}
	}
}
