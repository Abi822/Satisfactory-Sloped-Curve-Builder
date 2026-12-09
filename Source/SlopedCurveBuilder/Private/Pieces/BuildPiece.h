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
	static TOptional<FBuildPiece> BuiltBy(const AFGHologram* Hologram);

	const FPieceSize& GetSize() const { return Size; }
	double GetGridStep() const { return GridStep; }
	bool FollowsPathHeading() const { return Kind != EPieceKind::SquareFoundation; }
	bool SnapsToFoundationEdges() const { return Kind == EPieceKind::Wall; }
	bool CanLieWidthAlongPath() const { return Kind == EPieceKind::Wall; }
	bool LiesWidthAlongPath() const { return bWidthAlongPath; }
	FBuildPiece LaidWidthAlongPath(bool bLaysWidthAlongPath) const;
	bool SupportsShape(EBuildShape Shape) const;
	int32 ExitSideToward(TConstArrayView<FVector> GridSides, const FVector& LevelDirection) const;
	double StartLift(EStartPose Pose) const;
	FTransform ToBuildable(const FTransform& PieceTransform) const;
	FTransform ToBuildable(const FPlannedPiece& Planned) const;
	FTransform FillingBox(const FTransform& Box, const FVector& BoxSize) const;

private:
	static TOptional<FBuildPiece> FromFoundation(const UClass* BuildClass);
	static TOptional<FBuildPiece> FromPillar(const UClass* BuildClass);
	static TOptional<FBuildPiece> FromWall(const UClass* BuildClass);
	static TOptional<FBuildPiece> FromHologramClass(const AFGHologram& Hologram);

	bool LeavesOnlyAlongLength() const;
	double PivotHeightAboveBase() const;
	double OwnLength() const { return bWidthAlongPath ? Size.Width : Size.Length; }
	double OwnWidth() const { return bWidthAlongPath ? Size.Length : Size.Width; }
	FVector BuildableSize() const;
	FTransform TurnedSoWidthRunsAlongPath(const FTransform& PieceTransform) const;
	FTransform OwnPieceToBuildable(const FTransform& OwnPieceTransform) const;
	FTransform HeightLaidAlongPath(const FTransform& PieceTransform) const;

	EPieceKind Kind = EPieceKind::SquareFoundation;
	FPieceSize Size;
	double GridStep = 0.0;
	bool bWidthAlongPath = false;
};
