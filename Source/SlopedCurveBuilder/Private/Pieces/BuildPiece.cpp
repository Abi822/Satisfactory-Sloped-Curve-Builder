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
#include "Pieces/WallTypes.h"
#include "Pieces/FoundationTypes.h"

namespace BuildPieceTurns
{
	const FQuat HeightAlongPath(FVector(0.0, 1.0, 0.0), UE_DOUBLE_HALF_PI);
	const FQuat TurnedAround(FVector(0.0, 0.0, 1.0), UE_DOUBLE_PI);
	constexpr double LevelAcrossTolerance = 0.01;
}

TOptional<FBuildPiece> FBuildPiece::BuiltBy(const AFGHologram* Hologram)
{
	const AFGBuildableHologram* BuildableHologram = Cast<AFGBuildableHologram>(Hologram);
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

TOptional<FBuildPiece> FBuildPiece::FromHologramClass(const AFGHologram& Hologram)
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

TOptional<FBuildPiece> FBuildPiece::FromFoundation(const UClass* BuildClass)
{
	if (!FFoundationTypes::IsFoundation(BuildClass) || FFoundationTypes::IsRamp(BuildClass))
	{
		return {};
	}
	const AFGBuildableFoundation* Defaults = GetDefault<AFGBuildableFoundation>(const_cast<UClass*>(BuildClass));
	if (!Defaults || Defaults->mWidth < 50.f || !FMath::IsNearlyZero(Defaults->mElevation, 1.f))
	{
		return {};
	}
	FBuildPiece Piece;
	Piece.Size = FPieceSize{Defaults->mDepth, Defaults->mWidth, Defaults->mHeight};
	if (FMath::IsNearlyEqual(Defaults->mDepth, Defaults->mWidth, 1.f))
	{
		Piece.Kind = EPieceKind::SquareFoundation;
		return Piece;
	}
	if (FMath::IsNearlyEqual(Defaults->mDepth, 0.5f * Defaults->mWidth, 1.f))
	{
		Piece.Kind = EPieceKind::HalfFoundation;
		return Piece;
	}
	return {};
}

TOptional<FBuildPiece> FBuildPiece::FromPillar(const UClass* BuildClass)
{
	if (!BuildClass || !BuildClass->IsChildOf(AFGBuildablePillar::StaticClass()))
	{
		return {};
	}
	const AFGBuildablePillar* Defaults = GetDefault<AFGBuildablePillar>(const_cast<UClass*>(BuildClass));
	if (!Defaults || Defaults->IsSupport())
	{
		return {};
	}
	const FVector& PillarSize = Defaults->GetSize();
	const bool bIsLongPillar = PillarSize.X >= 1.0
		&& PillarSize.Y >= 50.0
		&& PillarSize.Z >= FMath::Max3(50.0, PillarSize.X - 1.0, PillarSize.Y - 1.0);
	if (!bIsLongPillar)
	{
		return {};
	}
	FBuildPiece Piece;
	Piece.Kind = EPieceKind::Pillar;
	Piece.Size = FPieceSize{PillarSize.Z, PillarSize.Y, PillarSize.X};
	return Piece;
}

TOptional<FBuildPiece> FBuildPiece::FromWall(const UClass* BuildClass)
{
	const AFGBuildableWall* Defaults = FWallTypes::StraightWallDefaults(BuildClass);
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

FBuildPiece FBuildPiece::LaidWidthAlongPath(bool bLaysWidthAlongPath) const
{
	if (!CanLieWidthAlongPath() || bLaysWidthAlongPath == bWidthAlongPath)
	{
		return *this;
	}
	FBuildPiece Laid = *this;
	Laid.bWidthAlongPath = bLaysWidthAlongPath;
	Swap(Laid.Size.Length, Laid.Size.Width);
	return Laid;
}

bool FBuildPiece::LeavesOnlyAlongLength() const
{
	return Kind == EPieceKind::HalfFoundation || Kind == EPieceKind::Wall;
}

int32 FBuildPiece::ExitSideToward(TConstArrayView<FVector> GridSides, const FVector& LevelDirection) const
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

double FBuildPiece::StartLift(EStartPose Pose) const
{
	const double RestingHeight = Pose == EStartPose::OnEdge ? Size.Width : (Pose == EStartPose::Upright ? Size.Length : Size.Thickness);
	return 0.5 * RestingHeight - PivotHeightAboveBase();
}

FTransform FBuildPiece::ToBuildable(const FPlannedPiece& Planned) const
{
	const bool bFacesItsPair = Kind == EPieceKind::HalfFoundation && Planned.bIsSecondOfPair && FBuilderConfig::PairsHalfFoundations();
	if (!bFacesItsPair)
	{
		return ToBuildable(Planned.Transform);
	}
	const FTransform& Transform = Planned.Transform;
	return FTransform(Transform.GetRotation() * BuildPieceTurns::TurnedAround, Transform.GetTranslation(), Transform.GetScale3D());
}

FTransform FBuildPiece::ToBuildable(const FTransform& PieceTransform) const
{
	return OwnPieceToBuildable(bWidthAlongPath ? TurnedSoWidthRunsAlongPath(PieceTransform) : PieceTransform);
}

FTransform FBuildPiece::TurnedSoWidthRunsAlongPath(const FTransform& PieceTransform) const
{
	const double AcrossRise = PieceTransform.GetRotation().GetAxisY().Z;
	const double LengthGoesAcross = AcrossRise < -BuildPieceTurns::LevelAcrossTolerance ? -1.0 : 1.0;
	const FQuat Turn(FVector::UpVector, LengthGoesAcross * UE_DOUBLE_HALF_PI);
	const FVector Scale = PieceTransform.GetScale3D();
	return FTransform(PieceTransform.GetRotation() * Turn, PieceTransform.GetTranslation(), FVector(Scale.Y, Scale.X, Scale.Z));
}

FTransform FBuildPiece::FillingBox(const FTransform& Box, const FVector& BoxSize) const
{
	const FVector Scale = BoxSize / BuildableSize().ComponentMax(FVector(1.0));
	const double PivotBelowCentre = Kind == EPieceKind::Wall ? 0.5 * BoxSize.Z : 0.0;
	const FVector Pivot = Box.GetLocation() - Box.GetUnitAxis(EAxis::Z) * PivotBelowCentre;
	return FTransform(Box.GetRotation(), Pivot, Scale);
}

FVector FBuildPiece::BuildableSize() const
{
	switch (Kind)
	{
	case EPieceKind::Pillar:
	case EPieceKind::Wall:
		return FVector(Size.Thickness, OwnWidth(), OwnLength());
	default:
		return FVector(Size.Width, Size.Length, Size.Thickness);
	}
}

FTransform FBuildPiece::OwnPieceToBuildable(const FTransform& OwnPieceTransform) const
{
	switch (Kind)
	{
	case EPieceKind::Pillar:
		return HeightLaidAlongPath(OwnPieceTransform);
	case EPieceKind::Wall:
	{
		FTransform Wall = HeightLaidAlongPath(OwnPieceTransform);
		Wall.SetTranslation(OwnPieceTransform.TransformPosition(FVector(-0.5 * OwnLength(), 0.0, 0.0)));
		return Wall;
	}
	default:
		return OwnPieceTransform;
	}
}

FTransform FBuildPiece::HeightLaidAlongPath(const FTransform& PieceTransform) const
{
	const FVector Scale = PieceTransform.GetScale3D();
	return FTransform(
		PieceTransform.GetRotation() * BuildPieceTurns::HeightAlongPath,
		PieceTransform.GetTranslation(),
		FVector(Scale.Z, Scale.Y, Scale.X));
}
