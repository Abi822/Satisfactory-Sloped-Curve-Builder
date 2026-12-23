#pragma once

#include "CoreMinimal.h"
#include "Choices/BuildShape.h"
#include "Geometry/Common/PieceSize.h"
#include "Pieces/StartPose.h"

class AFGHologram;
struct FPlannedPiece;

enum class EPieceKind : uint8
{
	SquareFoundation,
	HalfFoundation,
	Pillar,
	Wall,
};

class FBuildPiece
{
public:
	static TOptional<FBuildPiece> BuiltBy(const AFGHologram *Hologram);

	const FPieceSize &GetSize() const { return Size; }
	double GetGridStep() const { return GridStep; }
	bool FollowsPathHeading() const { return Kind != EPieceKind::SquareFoundation; }
	bool IsWall() const { return Kind == EPieceKind::Wall; }
	bool HasWidthAlongPath() const { return bWidthAlongPath; }
	FBuildPiece Turned(bool bWantsWidthAlongPath) const;
	bool SupportsShape(EBuildShape Shape) const;
	int32 ExitSideToward(TConstArrayView<FVector> GridSides, const FVector &LevelDirection) const;
	double StartLift(EStartPose Pose) const;
	FTransform ToBuildable(const FTransform &PieceTransform) const;
	FTransform ToBuildable(const FPlannedPiece &Planned) const;
	FTransform FillingBox(const FTransform &Box, const FVector &BoxSize) const;

private:
	static TOptional<FBuildPiece> FromFoundation(UClass *BuildClass);
	static TOptional<FBuildPiece> FromPillar(UClass *BuildClass);
	static TOptional<FBuildPiece> FromWall(UClass *BuildClass);
	static TOptional<FBuildPiece> FromHologramClass(const AFGHologram &Hologram);

	bool LeavesOnlyAlongLength() const;
	double PivotHeightAboveBase() const;
	double RestingHeight(EStartPose Pose) const;
	double BuildableHeight() const { return bWidthAlongPath ? Size.Width : Size.Length; }
	double BuildableWidth() const { return bWidthAlongPath ? Size.Length : Size.Width; }
	FVector BuildableSize() const;
	FTransform TurnedWidthAlongPath(const FTransform &PieceTransform) const;
	FTransform TurnedHeightAlongPath(const FTransform &PieceTransform) const;

	EPieceKind Kind = EPieceKind::SquareFoundation;
	FPieceSize Size;
	double GridStep = 0.0;
	bool bWidthAlongPath = false;
};
