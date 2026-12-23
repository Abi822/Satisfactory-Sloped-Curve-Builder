#include "Pieces/BuildPiece.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableWall.h"
#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"
#include "FGBuildablePillar.h"
#include "Geometry/Common/BuildPlan.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGFoundationHologram.h"
#include "Hologram/FGPillarHologram.h"
#include "Hologram/FGWallHologram.h"
#include "Hooks/HologramAccess.h"
#include "Pieces/FoundationTypes.h"
#include "Pieces/WallTypes.h"

namespace BuildPieceTurns
{
	const FQuat HeightAlongPath(FVector(0.0, 1.0, 0.0), UE_DOUBLE_HALF_PI);
	const FQuat TurnedAround(FVector(0.0, 0.0, 1.0), UE_DOUBLE_PI);
	constexpr double LevelAcrossTolerance = 0.01;
}

namespace BuildPieceLimits
{
	constexpr float SmallestSide = 50.f;
	constexpr float SizeTolerance = 1.f;
}

TOptional<FBuildPiece> FBuildPiece::BuiltBy(const AFGHologram *Hologram)
{
	const AFGBuildableHologram *BuildableHologram = Cast<AFGBuildableHologram>(Hologram);
	if (!BuildableHologram || BuildableHologram->GetParentHologram())
	{
		return {};
	}
	TOptional<FBuildPiece> Piece = FromHologramClass(*BuildableHologram);
	if (Piece)
	{
		Piece->GridStep = FHologramAccess::GridSnapSize(*BuildableHologram);
	}
	return Piece;
}

TOptional<FBuildPiece> FBuildPiece::FromHologramClass(const AFGHologram &Hologram)
{
	if (Hologram.IsA<AFGFoundationHologram>())
	{
		return FromFoundation(Hologram.GetBuildClass());
	}
	if (Hologram.IsA<AFGPillarHologram>())
	{
		return FromPillar(Hologram.GetBuildClass());
	}
	if (Hologram.IsA<AFGWallHologram>())
	{
		return FromWall(Hologram.GetBuildClass());
	}
	return {};
}

TOptional<FBuildPiece> FBuildPiece::FromFoundation(UClass *BuildClass)
{
	if (!FFoundationTypes::IsFoundation(BuildClass) || FFoundationTypes::IsRamp(BuildClass))
	{
		return {};
	}
	const AFGBuildableFoundation *Defaults = GetDefault<AFGBuildableFoundation>(BuildClass);
	if (!Defaults || Defaults->mWidth < BuildPieceLimits::SmallestSide || !FMath::IsNearlyZero(Defaults->mElevation, BuildPieceLimits::SizeTolerance))
	{
		return {};
	}
	FBuildPiece Piece;
	Piece.Size = FPieceSize{Defaults->mDepth, Defaults->mWidth, Defaults->mHeight};
	if (FMath::IsNearlyEqual(Defaults->mDepth, Defaults->mWidth, BuildPieceLimits::SizeTolerance))
	{
		Piece.Kind = EPieceKind::SquareFoundation;
		return Piece;
	}
	if (FMath::IsNearlyEqual(Defaults->mDepth, 0.5f * Defaults->mWidth, BuildPieceLimits::SizeTolerance))
	{
		Piece.Kind = EPieceKind::HalfFoundation;
		return Piece;
	}
	return {};
}

TOptional<FBuildPiece> FBuildPiece::FromPillar(UClass *BuildClass)
{
	if (!BuildClass || !BuildClass->IsChildOf(AFGBuildablePillar::StaticClass()))
	{
		return {};
	}
	const AFGBuildablePillar *Defaults = GetDefault<AFGBuildablePillar>(BuildClass);
	if (!Defaults || Defaults->IsSupport())
	{
		return {};
	}
	const FVector &PillarSize = Defaults->GetSize();
	const bool bHasUsableSize = PillarSize.X >= 1.0 && PillarSize.Y >= BuildPieceLimits::SmallestSide && PillarSize.Z >= BuildPieceLimits::SmallestSide;
	const bool bIsTallerThanWide = PillarSize.Z >= FMath::Max(PillarSize.X, PillarSize.Y) - BuildPieceLimits::SizeTolerance;
	if (!bHasUsableSize || !bIsTallerThanWide)
	{
		return {};
	}
	FBuildPiece Piece;
	Piece.Kind = EPieceKind::Pillar;
	Piece.Size = FPieceSize{PillarSize.Z, PillarSize.Y, PillarSize.X};
	return Piece;
}

TOptional<FBuildPiece> FBuildPiece::FromWall(UClass *BuildClass)
{
	const AFGBuildableWall *Defaults = FWallTypes::StraightWallDefaults(BuildClass);
	if (!Defaults)
	{
		return {};
	}
	FBuildPiece Piece;
	Piece.Kind = EPieceKind::Wall;
	Piece.Size = FPieceSize{Defaults->mHeight, Defaults->mWidth, FWallTypes::Thickness(*Defaults)};
	return Piece;
}

bool FBuildPiece::SupportsShape(EBuildShape Shape) const
{
	switch (Kind)
	{
	case EPieceKind::Pillar:
		return Shape != EBuildShape::SmoothTurn;
	case EPieceKind::Wall:
		return Shape == EBuildShape::SmoothBridge || FBuilderChoices::IsCurve(Shape);
	default:
		return true;
	}
}

FBuildPiece FBuildPiece::Turned(bool bWantsWidthAlongPath) const
{
	FBuildPiece Piece = *this;
	if (IsWall() && bWantsWidthAlongPath != bWidthAlongPath)
	{
		Piece.bWidthAlongPath = bWantsWidthAlongPath;
		Swap(Piece.Size.Length, Piece.Size.Width);
	}
	return Piece;
}

bool FBuildPiece::LeavesOnlyAlongLength() const
{
	return Kind == EPieceKind::HalfFoundation || IsWall();
}

int32 FBuildPiece::ExitSideToward(TConstArrayView<FVector> GridSides, const FVector &LevelDirection) const
{
	const int32 MostAligned = FLevelDirections::IndexOfMostAligned(GridSides, LevelDirection);
	if (!LeavesOnlyAlongLength() || MostAligned % 2 == 0)
	{
		return MostAligned;
	}
	return FVector::DotProduct(GridSides[0], LevelDirection) >= 0.0 ? 0 : 2;
}

double FBuildPiece::PivotHeightAboveBase() const
{
	switch (Kind)
	{
	case EPieceKind::Pillar:
		return 0.5 * Size.Length;
	case EPieceKind::Wall:
		return 0.0;
	default:
		return 0.5 * Size.Thickness;
	}
}

double FBuildPiece::RestingHeight(EStartPose Pose) const
{
	switch (Pose)
	{
	case EStartPose::OnEdge:
		return Size.Width;
	case EStartPose::Upright:
		return Size.Length;
	default:
		return Size.Thickness;
	}
}

double FBuildPiece::StartLift(EStartPose Pose) const
{
	return 0.5 * RestingHeight(Pose) - PivotHeightAboveBase();
}

FTransform FBuildPiece::ToBuildable(const FPlannedPiece &Planned) const
{
	FTransform Transform = Planned.Transform;
	const bool bFacesItsPair = Kind == EPieceKind::HalfFoundation && Planned.bIsSecondOfPair && FBuilderConfig::PairsHalfFoundations();
	if (bFacesItsPair)
	{
		Transform.SetRotation(Transform.GetRotation() * BuildPieceTurns::TurnedAround);
	}
	return ToBuildable(Transform);
}

FTransform FBuildPiece::ToBuildable(const FTransform &PieceTransform) const
{
	const FTransform Laid = bWidthAlongPath ? TurnedWidthAlongPath(PieceTransform) : PieceTransform;
	switch (Kind)
	{
	case EPieceKind::Pillar:
		return TurnedHeightAlongPath(Laid);
	case EPieceKind::Wall:
	{
		FTransform Wall = TurnedHeightAlongPath(Laid);
		Wall.SetTranslation(Laid.TransformPosition(FVector(-0.5 * BuildableHeight(), 0.0, 0.0)));
		return Wall;
	}
	default:
		return Laid;
	}
}

FTransform FBuildPiece::TurnedWidthAlongPath(const FTransform &PieceTransform) const
{
	const double AcrossRise = PieceTransform.GetRotation().GetAxisY().Z;
	const double TurnSign = AcrossRise < -BuildPieceTurns::LevelAcrossTolerance ? -1.0 : 1.0;
	const FQuat Turn(FVector::UpVector, TurnSign * UE_DOUBLE_HALF_PI);
	const FVector Scale = PieceTransform.GetScale3D();
	return FTransform(PieceTransform.GetRotation() * Turn, PieceTransform.GetTranslation(), FVector(Scale.Y, Scale.X, Scale.Z));
}

FTransform FBuildPiece::TurnedHeightAlongPath(const FTransform &PieceTransform) const
{
	const FVector Scale = PieceTransform.GetScale3D();
	return FTransform(PieceTransform.GetRotation() * BuildPieceTurns::HeightAlongPath, PieceTransform.GetTranslation(), FVector(Scale.Z, Scale.Y, Scale.X));
}

FTransform FBuildPiece::FillingBox(const FTransform &Box, const FVector &BoxSize) const
{
	const FVector Scale = BoxSize / BuildableSize().ComponentMax(FVector(1.0));
	const double PivotBelowCentre = IsWall() ? 0.5 * BoxSize.Z : 0.0;
	const FVector Pivot = Box.GetLocation() - Box.GetUnitAxis(EAxis::Z) * PivotBelowCentre;
	return FTransform(Box.GetRotation(), Pivot, Scale);
}

FVector FBuildPiece::BuildableSize() const
{
	switch (Kind)
	{
	case EPieceKind::Pillar:
	case EPieceKind::Wall:
		return FVector(Size.Thickness, BuildableWidth(), BuildableHeight());
	default:
		return FVector(Size.Width, Size.Length, Size.Thickness);
	}
}
