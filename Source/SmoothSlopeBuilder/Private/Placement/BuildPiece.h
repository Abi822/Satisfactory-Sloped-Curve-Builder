#pragma once

#include "CoreMinimal.h"
#include "BuildModes/BuildKind.h"
#include "Geometry/PieceSize.h"
#include "Placement/StartPose.h"

class AFGHologram;
struct FPlannedFoundation;

enum class EPieceKind : uint8
{
	SquareFoundation,
	HalfFoundation,
	Pillar,
};

class FBuildPiece
{
public:
	static TOptional<FBuildPiece> BuiltBy(const AFGHologram* Hologram);

	const FPieceSize& GetSize() const { return Size; }
	bool IsFoundation() const { return Kind != EPieceKind::Pillar; }
	bool FollowsPathHeading() const { return Kind != EPieceKind::SquareFoundation; }
	bool SupportsShape(EBuildKind Shape) const;
	int32 ExitSideToward(TConstArrayView<FVector> GridSides, const FVector& LevelDirection) const;
	double StartLift(EStartPose Pose) const;
	FTransform ToBuildable(const FTransform& PieceTransform) const;
	FTransform ToBuildable(const FPlannedFoundation& Foundation) const;

private:
	static TOptional<FBuildPiece> FromFoundation(const UClass* BuildClass);
	static TOptional<FBuildPiece> FromPillar(const UClass* BuildClass);

	EPieceKind Kind = EPieceKind::SquareFoundation;
	FPieceSize Size;
};
