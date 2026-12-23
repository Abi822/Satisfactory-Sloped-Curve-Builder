#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Geometry/Common/LevelDirections.h"

class AFGBuildableFoundation;
class AFGBuildableWall;

struct FSupportEdge
{
	FVector TopEdge = FVector::ZeroVector;
	double Tilt = 0.0;
	double FaceLean = 0.0;
};

class FAimedSupport
{
public:
	static TOptional<FAimedSupport> FromHit(const FHitResult &Hit);

	const FTransform &GetTransform() const { return Transform; }
	FVector GetLocation() const { return Block.GetLocation(); }
	const FTransform &GetBlock() const { return Block; }
	const FVector &GetBlockSize() const { return BlockSize; }

	bool IsRamp() const;
	bool IsWall() const { return bIsWall; }
	bool IsAimedAtTop() const;
	bool CanStandOnTop() const;
	FVector LeavingDirectionToward(const FVector &Point) const;
	FVector LeavingDirectionNearAim() const;
	FVector OffsetNearAim(double PieceExtent, double GridStep) const;
	double OffsetNearAimAlong(const FVector &Axis, double PieceExtent, double GridStep) const;
	double RoomAlong(const FVector &Axis, double PieceExtent) const;
	double SizeAlong(const FVector &Direction) const;
	double RampTopTilt(const FVector &Direction) const;
	TOptional<FSupportEdge> EdgeLeaving(const FVector &Direction) const;
	TOptional<FSupportEdge> EdgeEntering(const FVector &Direction) const;

private:
	FAimedSupport(UClass *InBuildableClass, const FTransform &InTransform, const FHitResult &InHit);

	static TOptional<FAimedSupport> FromLightweightHit(const FHitResult &Hit);
	static bool CanSupport(UClass *BuildableClass);
	void TakeWallBlock(const AFGBuildableWall &Wall);
	const AFGBuildableFoundation &FoundationDefaults() const;
	FLevelDirections::FFourDirections LeavingDirections() const;
	FVector LevelAxis(EAxis::Type Axis) const;
	FVector AimPoint() const;
	FVector AimNormal() const;
	bool RunsAlongLocalX(const FVector &Direction) const;
	FVector GridPointNearAim(double GridStep) const;
	TOptional<FSupportEdge> EdgeOnSide(const FVector &Direction, double SideSign) const;
	TOptional<FSupportEdge> RampEdgeAt(const FVector &EdgeCentre, const FVector &Direction) const;

	UClass *BuildableClass = nullptr;
	FTransform Transform;
	FHitResult Hit;
	FTransform Block;
	FVector BlockSize = FVector::ZeroVector;
	bool bIsWall = false;
};
