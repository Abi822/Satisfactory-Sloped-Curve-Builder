#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Geometry/Common/LevelDirections.h"

class AFGBuildableFoundation;

struct FSupportEdge
{
	FVector TopEdge = FVector::ZeroVector;
	double Tilt = 0.0;
	double FaceLean = 0.0;
};

class FAimedSupport
{
public:
	static TOptional<FAimedSupport> FromHit(const FHitResult& Hit);

	const FTransform& GetTransform() const { return Transform; }
	FVector GetLocation() const { return Block.GetLocation(); }
	const FTransform& GetBlock() const { return Block; }
	const FVector& GetBlockSize() const { return BlockSize; }

	bool IsRamp() const;
	bool IsWall() const { return bIsWall; }
	bool IsAimedAtTop() const;
	FLevelDirections::FFourDirections LevelAxes() const;
	FLevelDirections::FFourDirections LeavingDirections() const;
	FVector LeavingDirectionNearAim() const;
	double OffsetNearAimAlong(const FVector& Axis, double PieceExtent, double GridStep) const;
	double SizeAlong(const FVector& Direction) const;
	double RampTopTilt(const FVector& Direction) const;
	TOptional<FSupportEdge> EdgeFacing(const FVector& Direction, bool bFarEdge) const;

private:
	FAimedSupport(UClass* InBuildableClass, const FTransform& InTransform, const FHitResult& InHit);

	static bool CanSupport(const UClass* BuildableClass);
	const AFGBuildableFoundation& FoundationDefaults() const;
	bool RunsAlongLocalX(const FVector& Direction) const;
	FVector GridPointNearAim(double GridStep) const;

	UClass* BuildableClass = nullptr;
	FTransform Transform;
	FHitResult Hit;
	FTransform Block;
	FVector BlockSize = FVector::ZeroVector;
	bool bIsWall = false;
};
