#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"

#include "Pieces/SnappedEdge.h"
#include "Pieces/StartPose.h"

class AFGBuildableHologram;
class FBuildPiece;

class FPlacedStart
{
public:
	static FPlacedStart TakeFrom(AFGBuildableHologram& Hologram, const FHitResult& Aim, const FBuildPiece& Piece);
	static TOptional<FPlacedStart> OnSupportEdgeNearAim(const FHitResult& Aim, const FBuildPiece& Piece, EStartPose Pose, const TOptional<FTransform>& VanillaWall);
	static void CollectLanesBeside(const AFGBuildableHologram& Hologram, const FHitResult& Aim, int32 LaneCount, const FBuildPiece& Piece, TArray<FTransform>& OutWorldTransforms);
	static void CollectLanesBeside(const FTransform& PlacedTransform, const FVector& Right, int32 LaneCount, const FBuildPiece& Piece, TArray<FTransform>& OutWorldTransforms);

	const FTransform& GetTransform() const { return Transform; }
	int32 GetSideFacingAway() const { return SideFacingAway; }
	bool LeavesFixedSide() const { return bLeavesFixedSide; }
	FVector LaneRight() const;
	void MoveBy(const FVector& Offset);
	void FitTo(const FBuildPiece& Piece, EStartPose Pose);
	FTransform StandingOnEdge(const FBuildPiece& Piece) const;

private:
	static int32 SideFacingAwayFrom(double YawDegrees, const FHitResult& Aim, const FBuildPiece& Piece);
	static FTransform OnEdge(const FSnappedEdge& Edge, const FVector& ViewDirection, const FBuildPiece& Piece, EStartPose Pose);

	FTransform Transform;
	TOptional<FSnappedEdge> SnappedEdge;
	FVector ViewDirection = FVector::ZeroVector;
	int32 SideFacingAway = 0;
	bool bLeavesFixedSide = false;
};
