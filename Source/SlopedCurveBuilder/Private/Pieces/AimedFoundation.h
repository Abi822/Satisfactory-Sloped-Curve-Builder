#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Geometry/Common/LevelDirections.h"

class AFGBuildableFoundation;

struct FFoundationEdge
{
	FVector TopEdge = FVector::ZeroVector;
	double Tilt = 0.0;
	double FaceLean = 0.0;
};

class FAimedFoundation
{
public:
	static TOptional<FAimedFoundation> FromHit(const FHitResult& Hit);

	const FTransform& GetTransform() const { return Transform; }
	FVector GetLocation() const { return Transform.GetLocation(); }
	const FHitResult& GetHit() const { return Hit; }

	bool IsRamp() const;
	bool IsAimedAtTop() const;
	FLevelDirections::FFourDirections LevelAxes() const;
	FVector GridPointNearAim(double GridStep) const;
	double SizeAlong(const FVector& Direction) const;
	double RampTopTilt(const FVector& Direction) const;
	TOptional<FFoundationEdge> EdgeFacing(const FVector& Direction, bool bFarEdge) const;

private:
	FAimedFoundation(UClass* InBuildableClass, const FTransform& InTransform, const FHitResult& InHit);

	const AFGBuildableFoundation& Defaults() const;
	bool RunsAlongLocalX(const FVector& Direction) const;

	UClass* BuildableClass = nullptr;
	FTransform Transform;
	FHitResult Hit;
};
