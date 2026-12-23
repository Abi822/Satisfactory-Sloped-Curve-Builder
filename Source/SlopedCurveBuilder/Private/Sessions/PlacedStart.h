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
	static FPlacedStart TakeFrom(const AFGBuildableHologram &Hologram, const FHitResult &Aim, const FBuildPiece &Piece);
	static TOptional<FPlacedStart> OnEdgeNearAim(const FHitResult &Aim, const FBuildPiece &Piece, EStartPose Pose, const TOptional<FTransform> &VanillaWall);

	const FTransform &GetTransform() const { return Transform; }
	int32 GetSideFacingAway() const { return SideFacingAway; }
	bool IsOnEdge() const { return SnappedEdge.IsSet(); }
	void MoveBy(const FVector &Offset);
	void FitTo(const FBuildPiece &Piece, EStartPose Pose);
	FTransform StandingOnEdge(const FBuildPiece &Piece) const;
	void AddLanesBeside(const FTransform &Hologram, int32 LaneCount, const FBuildPiece &Piece, TArray<FTransform> &OutWorldTransforms) const;

private:
	static FVector ViewDirectionOf(const FHitResult &Aim);
	static FTransform OnEdge(const FSnappedEdge &Edge, const FVector &ViewDirection, const FBuildPiece &Piece, EStartPose Pose);

	FTransform Transform;
	TOptional<FSnappedEdge> SnappedEdge;
	FVector ViewDirection = FVector::ZeroVector;
	int32 SideFacingAway = 0;
};
