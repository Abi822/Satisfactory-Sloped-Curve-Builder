#include "Placement/BuildPiece.h"

#include "Buildables/FGBuildableFoundation.h"
#include "Config/BuilderConfig.h"
#include "FGBuildablePillar.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/SlopePlan.h"
#include "Hologram/FGFoundationHologram.h"
#include "Hologram/FGPillarHologram.h"
#include "Placement/FoundationTypes.h"

namespace BuildPieceTurns
{
	const FQuat PillarLyingAlongX(FVector::YAxisVector, UE_DOUBLE_HALF_PI);
	const FQuat TurnedAround(FVector::ZAxisVector, UE_DOUBLE_PI);
}

TOptional<FBuildPiece> FBuildPiece::BuiltBy(const AFGHologram* Hologram)
{
	if (!Hologram || Hologram->GetParentHologram())
	{
		return {};
	}
	if (Hologram->IsA<AFGFoundationHologram>())
	{
		return FromFoundation(Hologram->GetBuildClass());
	}
	if (Hologram->IsA<AFGPillarHologram>())
	{
		return FromPillar(Hologram->GetBuildClass());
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

bool FBuildPiece::SupportsShape(EBuildKind Shape) const
{
	return Kind == EPieceKind::SquareFoundation
		|| Shape == EBuildKind::SmoothSlope
		|| Shape == EBuildKind::SmoothBridge
		|| Shape == EBuildKind::JCurve
		|| Shape == EBuildKind::CCurve;
}

int32 FBuildPiece::ExitSideToward(TConstArrayView<FVector> GridSides, const FVector& LevelDirection) const
{
	const int32 MostAligned = FLevelDirections::IndexOfMostAligned(GridSides, LevelDirection);
	const bool bCanLeaveSideways = Kind != EPieceKind::HalfFoundation;
	if (bCanLeaveSideways || MostAligned % 2 == 0)
	{
		return MostAligned;
	}
	return FVector::DotProduct(GridSides[0], LevelDirection) >= 0.0 ? 0 : 2;
}

double FBuildPiece::StartLift(EStartPose Pose) const
{
	const double RestingHeight = Pose == EStartPose::OnEdge ? Size.Width : (Pose == EStartPose::Upright ? Size.Length : Size.Thickness);
	const double RestingHalfHeight = 0.5 * RestingHeight;
	const double HologramHalfHeight = 0.5 * (Kind == EPieceKind::Pillar ? Size.Length : Size.Thickness);
	return RestingHalfHeight - HologramHalfHeight;
}

FTransform FBuildPiece::ToBuildable(const FPlannedFoundation& Foundation) const
{
	const bool bFacesItsPair = Kind == EPieceKind::HalfFoundation && Foundation.bIsSecondOfPair && FBuilderConfig::PairsHalfFoundations();
	if (!bFacesItsPair)
	{
		return ToBuildable(Foundation.Transform);
	}
	const FTransform& Transform = Foundation.Transform;
	return FTransform(Transform.GetRotation() * BuildPieceTurns::TurnedAround, Transform.GetTranslation(), Transform.GetScale3D());
}

FTransform FBuildPiece::ToBuildable(const FTransform& PieceTransform) const
{
	if (Kind != EPieceKind::Pillar)
	{
		return PieceTransform;
	}
	const FVector Scale = PieceTransform.GetScale3D();
	return FTransform(
		PieceTransform.GetRotation() * BuildPieceTurns::PillarLyingAlongX,
		PieceTransform.GetTranslation(),
		FVector(Scale.Z, Scale.Y, Scale.X));
}
