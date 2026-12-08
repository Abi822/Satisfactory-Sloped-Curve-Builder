#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"

class AFGBuildableHologram;

class FPlacedStart
{
public:
	static FPlacedStart TakeFrom(AFGBuildableHologram& Hologram, const FHitResult& Aim);
	static void CollectLanesBeside(const AFGBuildableHologram& Hologram, const FHitResult& Aim, int32 LaneCount, double FoundationSize, TArray<FTransform>& OutWorldTransforms);

	const FTransform& GetTransform() const { return Transform; }
	int32 GetSideFacingAway() const { return SideFacingAway; }
	void MoveBy(const FVector& Offset) { Transform.AddToTranslation(Offset); }

private:
	static int32 SideFacingAwayFrom(double YawDegrees, const FHitResult& Aim);

	FTransform Transform;
	int32 SideFacingAway = 0;
};
