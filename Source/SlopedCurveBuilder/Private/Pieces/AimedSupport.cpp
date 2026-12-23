#include "Pieces/AimedSupport.h"
#include "AbstractInstanceManager.h"
#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableWall.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "FGLightweightBuildableSubsystem.h"
#include "InstanceData.h"
#include "Pieces/FoundationTypes.h"
#include "Pieces/WallTypes.h"

namespace AimedSupportLimits
{
	constexpr double SteepestTopNormal = 0.5;
	constexpr double SmallestAlignment = 0.999;
	constexpr double LargestAcrossTilt = 0.02;
	constexpr double DesignedTiltToleranceDegrees = 0.5;
	constexpr double SlopedTiltDegrees = 1.0;
	constexpr double LevelTiltDegrees = 0.05;
}

FAimedSupport::FAimedSupport(UClass *InBuildableClass, const FTransform &InTransform, const FHitResult &InHit)
	: BuildableClass(InBuildableClass), Transform(InTransform), Hit(InHit)
{
	Block = FTransform(Transform.GetRotation(), Transform.GetLocation());
	if (const AFGBuildableWall *Wall = FWallTypes::StraightWallDefaults(BuildableClass))
	{
		bIsWall = true;
		TakeWallBlock(*Wall);
		return;
	}
	const AFGBuildableFoundation &Foundation = FoundationDefaults();
	BlockSize = FVector(Foundation.mWidth, Foundation.mDepth, Foundation.mHeight) * Transform.GetScale3D().GetAbs();
}

void FAimedSupport::TakeWallBlock(const AFGBuildableWall &Wall)
{
	const FVector Facing = Transform.GetUnitAxis(EAxis::X);
	const FVector Upward = Transform.GetUnitAxis(EAxis::Z);
	Block.SetLocation(Transform.TransformPosition(FVector(0.0, 0.0, 0.5 * Wall.mHeight)));
	BlockSize = FVector(FWallTypes::Thickness(Wall), Wall.mWidth, Wall.mHeight) * Transform.GetScale3D().GetAbs();

	const bool bLiesFlat = FMath::Abs(Facing.Z) > FMath::Abs(Upward.Z);
	if (bLiesFlat)
	{
		Block.SetRotation(FRotationMatrix::MakeFromXZ(Upward, Facing * FMath::Sign(Facing.Z)).ToQuat());
		Swap(BlockSize.X, BlockSize.Z);
	}
}

bool FAimedSupport::CanSupport(UClass *BuildableClass)
{
	return FFoundationTypes::IsFoundation(BuildableClass) || FWallTypes::StraightWallDefaults(BuildableClass) != nullptr;
}

TOptional<FAimedSupport> FAimedSupport::FromHit(const FHitResult &Hit)
{
	if (!Hit.bBlockingHit)
	{
		return {};
	}
	const AFGBuildable *Buildable = Cast<AFGBuildable>(Hit.GetActor());
	if (Buildable && CanSupport(Buildable->GetClass()))
	{
		return FAimedSupport(Buildable->GetClass(), Buildable->GetActorTransform(), Hit);
	}
	return FromLightweightHit(Hit);
}

TOptional<FAimedSupport> FAimedSupport::FromLightweightHit(const FHitResult &Hit)
{
	const UInstancedStaticMeshComponent *InstanceMeshes = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
	AAbstractInstanceManager *InstanceManager = InstanceMeshes ? AAbstractInstanceManager::GetInstanceManager(InstanceMeshes->GetWorld()) : nullptr;
	FInstanceHandle Handle;
	if (!InstanceManager || !InstanceManager->ResolveHit(Hit, Handle))
	{
		return {};
	}
	FLightweightBuildableInstanceRef Buildable;
	if (!AFGLightweightBuildableSubsystem::ResolveLightweightInstance(Handle, Buildable) || !CanSupport(Buildable.GetBuildableClass()))
	{
		return {};
	}
	return FAimedSupport(Buildable.GetBuildableClass(), Buildable.GetBuildableTransform(), Hit);
}

const AFGBuildableFoundation &FAimedSupport::FoundationDefaults() const
{
	return *GetDefault<AFGBuildableFoundation>(BuildableClass);
}

bool FAimedSupport::IsRamp() const
{
	return FFoundationTypes::IsRamp(BuildableClass);
}

bool FAimedSupport::IsAimedAtTop() const
{
	return Hit.ImpactNormal.Z > AimedSupportLimits::SteepestTopNormal;
}

bool FAimedSupport::CanStandOnTop() const
{
	return !IsRamp() || IsAimedAtTop();
}

FVector FAimedSupport::AimPoint() const
{
	return FVector(Hit.ImpactPoint);
}

FVector FAimedSupport::AimNormal() const
{
	return FVector(Hit.ImpactNormal).GetSafeNormal();
}

FVector FAimedSupport::LevelAxis(EAxis::Type Axis) const
{
	return FLevelDirections::LevelPart(Block.GetUnitAxis(Axis));
}

FLevelDirections::FFourDirections FAimedSupport::LeavingDirections() const
{
	const FVector LevelX = LevelAxis(EAxis::X);
	if (bIsWall)
	{
		return FLevelDirections::FFourDirections{LevelX, -LevelX};
	}
	const FVector LevelY = LevelAxis(EAxis::Y);
	return FLevelDirections::FFourDirections{LevelX, -LevelX, LevelY, -LevelY};
}

FVector FAimedSupport::LeavingDirectionToward(const FVector &Point) const
{
	const FLevelDirections::FFourDirections Directions = LeavingDirections();
	return Directions[FLevelDirections::IndexOfMostAligned(Directions, Point - GetLocation())];
}

FVector FAimedSupport::LeavingDirectionNearAim() const
{
	return LeavingDirectionToward(AimPoint());
}

FVector FAimedSupport::GridPointNearAim(double GridStep) const
{
	const FVector LocalAim = Block.InverseTransformPosition(AimPoint());
	const FVector LocalGridPoint(FMath::GridSnap(LocalAim.X, GridStep), FMath::GridSnap(LocalAim.Y, GridStep), LocalAim.Z);
	return Block.TransformPosition(LocalGridPoint);
}

double FAimedSupport::RoomAlong(const FVector &Axis, double PieceExtent) const
{
	return FMath::Max(0.5 * (SizeAlong(Axis) - PieceExtent), 0.0);
}

double FAimedSupport::OffsetNearAimAlong(const FVector &Axis, double PieceExtent, double GridStep) const
{
	const double Room = RoomAlong(Axis, PieceExtent);
	return FMath::Clamp(FVector::DotProduct(GridPointNearAim(GridStep) - GetLocation(), Axis), -Room, Room);
}

FVector FAimedSupport::OffsetNearAim(double PieceExtent, double GridStep) const
{
	FVector Offset = FVector::ZeroVector;
	for (const FVector &Axis : {LevelAxis(EAxis::X), LevelAxis(EAxis::Y)})
	{
		Offset += Axis * OffsetNearAimAlong(Axis, PieceExtent, GridStep);
	}
	return Offset;
}

bool FAimedSupport::RunsAlongLocalX(const FVector &Direction) const
{
	return FMath::Abs(FVector::DotProduct(LevelAxis(EAxis::X), Direction)) >= FMath::Abs(FVector::DotProduct(LevelAxis(EAxis::Y), Direction));
}

double FAimedSupport::SizeAlong(const FVector &Direction) const
{
	return RunsAlongLocalX(Direction) ? BlockSize.X : BlockSize.Y;
}

double FAimedSupport::RampTopTilt(const FVector &Direction) const
{
	const FVector Normal = AimNormal();
	const double MeasuredTilt = FMath::Atan2(FVector::DotProduct(Normal, Direction), Normal.Z);
	const double DesignedTilt = FMath::Atan2(static_cast<double>(FoundationDefaults().mElevation), FMath::Max(SizeAlong(Direction), 1.0));

	const double Steepness = FMath::Abs(MeasuredTilt);
	const bool bIsSloped = Steepness > FMath::DegreesToRadians(AimedSupportLimits::SlopedTiltDegrees);
	const bool bIsNearDesignedTilt = FMath::Abs(Steepness - DesignedTilt) < FMath::DegreesToRadians(AimedSupportLimits::DesignedTiltToleranceDegrees);
	if (bIsSloped && bIsNearDesignedTilt)
	{
		return FMath::Sign(MeasuredTilt) * DesignedTilt;
	}
	const bool bIsLevel = Steepness <= FMath::DegreesToRadians(AimedSupportLimits::LevelTiltDegrees);
	return bIsLevel ? 0.0 : MeasuredTilt;
}

TOptional<FSupportEdge> FAimedSupport::EdgeLeaving(const FVector &Direction) const
{
	return EdgeOnSide(Direction, 1.0);
}

TOptional<FSupportEdge> FAimedSupport::EdgeEntering(const FVector &Direction) const
{
	return EdgeOnSide(Direction, -1.0);
}

TOptional<FSupportEdge> FAimedSupport::EdgeOnSide(const FVector &Direction, double SideSign) const
{
	const bool bAlongX = RunsAlongLocalX(Direction);
	if (bIsWall && !bAlongX)
	{
		return {};
	}
	const FVector LocalAlong = Block.GetUnitAxis(bAlongX ? EAxis::X : EAxis::Y);
	const FVector Across = Block.GetUnitAxis(bAlongX ? EAxis::Y : EAxis::X);
	const double Alignment = FVector::DotProduct(FLevelDirections::LevelPart(LocalAlong), Direction);
	const bool bLinesUp = FMath::Abs(Alignment) >= AimedSupportLimits::SmallestAlignment;
	const bool bIsLevelAcross = FMath::Abs(Across.Z) <= AimedSupportLimits::LargestAcrossTilt;
	const bool bFacesUp = Block.GetUnitAxis(EAxis::Z).Z >= AimedSupportLimits::SteepestTopNormal;
	if (!bLinesUp || !bIsLevelAcross || !bFacesUp)
	{
		return {};
	}

	const FVector Along = LocalAlong * FMath::Sign(Alignment);
	const FVector EdgeCentre = Block.GetLocation() + Along * (SideSign * 0.5 * SizeAlong(Direction));
	if (IsRamp())
	{
		return RampEdgeAt(EdgeCentre, Direction);
	}
	const FVector TopEdge = EdgeCentre + Block.GetUnitAxis(EAxis::Z) * (0.5 * BlockSize.Z);
	const double Tilt = FMath::Atan2(-Along.Z, Along.Size2D());
	return FSupportEdge{TopEdge, Tilt, Tilt};
}

TOptional<FSupportEdge> FAimedSupport::RampEdgeAt(const FVector &EdgeCentre, const FVector &Direction) const
{
	const FVector Normal = AimNormal();
	const bool bSlopesAcross = FMath::Abs(FVector::DotProduct(Normal, FLevelDirections::RightOf(Direction))) > AimedSupportLimits::LargestAcrossTilt;
	if (Normal.Z < AimedSupportLimits::SteepestTopNormal || bSlopesAcross)
	{
		return {};
	}
	const double Tilt = RampTopTilt(Direction);
	const double TopHeight = AimPoint().Z - FMath::Tan(Tilt) * FVector::DotProduct(EdgeCentre - AimPoint(), Direction);
	return FSupportEdge{FVector(EdgeCentre.X, EdgeCentre.Y, TopHeight), Tilt, 0.0};
}
