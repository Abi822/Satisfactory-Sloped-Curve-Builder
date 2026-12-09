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

FAimedSupport::FAimedSupport(UClass* InBuildableClass, const FTransform& InTransform, const FHitResult& InHit)
	: BuildableClass(InBuildableClass)
	, Transform(InTransform)
	, Hit(InHit)
{
	const FVector Scale = Transform.GetScale3D().GetAbs();
	Block = FTransform(Transform.GetRotation(), Transform.GetLocation());
	const AFGBuildableWall* WallDefaults = FWallTypes::StraightWallDefaults(BuildableClass);
	if (!WallDefaults)
	{
		const AFGBuildableFoundation& Foundation = FoundationDefaults();
		BlockSize = FVector(Foundation.mWidth, Foundation.mDepth, Foundation.mHeight) * Scale;
		return;
	}

	bIsWall = true;
	const FVector WallSize = FVector(FWallTypes::Thickness(*WallDefaults), WallDefaults->mWidth, WallDefaults->mHeight) * Scale;
	Block.SetLocation(Transform.TransformPosition(FVector(0.0, 0.0, 0.5 * WallDefaults->mHeight)));
	const FVector Facing = Transform.GetUnitAxis(EAxis::X);
	const FVector Upward = Transform.GetUnitAxis(EAxis::Z);
	const bool bLiesFlat = FMath::Abs(Facing.Z) > FMath::Abs(Upward.Z);
	if (!bLiesFlat)
	{
		BlockSize = WallSize;
		return;
	}
	Block.SetRotation(FRotationMatrix::MakeFromXZ(Upward, Facing * FMath::Sign(Facing.Z)).ToQuat());
	BlockSize = FVector(WallSize.Z, WallSize.Y, WallSize.X);
}

bool FAimedSupport::CanSupport(const UClass* BuildableClass)
{
	return FFoundationTypes::IsFoundation(BuildableClass) || FWallTypes::StraightWallDefaults(BuildableClass) != nullptr;
}

TOptional<FAimedSupport> FAimedSupport::FromHit(const FHitResult& Hit)
{
	if (!Hit.bBlockingHit)
	{
		return {};
	}
	const AFGBuildable* BuildableActor = Cast<AFGBuildable>(Hit.GetActor());
	if (BuildableActor && CanSupport(BuildableActor->GetClass()))
	{
		return FAimedSupport(BuildableActor->GetClass(), BuildableActor->GetActorTransform(), Hit);
	}
	const UInstancedStaticMeshComponent* InstanceMeshes = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
	if (!InstanceMeshes)
	{
		return {};
	}

	AAbstractInstanceManager* InstanceManager = AAbstractInstanceManager::GetInstanceManager(InstanceMeshes->GetWorld());
	FInstanceHandle InstanceHandle;
	if (!InstanceManager || !InstanceManager->ResolveHit(Hit, InstanceHandle))
	{
		return {};
	}
	FLightweightBuildableInstanceRef LightweightInstance;
	if (!AFGLightweightBuildableSubsystem::ResolveLightweightInstance(InstanceHandle, LightweightInstance))
	{
		return {};
	}
	UClass* InstanceClass = LightweightInstance.GetBuildableClass();
	if (!CanSupport(InstanceClass))
	{
		return {};
	}
	return FAimedSupport(InstanceClass, LightweightInstance.GetBuildableTransform(), Hit);
}

const AFGBuildableFoundation& FAimedSupport::FoundationDefaults() const
{
	return *GetDefault<AFGBuildableFoundation>(BuildableClass);
}

bool FAimedSupport::IsRamp() const
{
	return FFoundationTypes::IsRamp(BuildableClass);
}

bool FAimedSupport::IsAimedAtTop() const
{
	return Hit.ImpactNormal.Z > 0.5;
}

FLevelDirections::FFourDirections FAimedSupport::LevelAxes() const
{
	const FVector LevelX = FLevelDirections::LevelPart(Block.GetUnitAxis(EAxis::X));
	const FVector LevelY = FLevelDirections::LevelPart(Block.GetUnitAxis(EAxis::Y));
	return FLevelDirections::FFourDirections{LevelX, -LevelX, LevelY, -LevelY};
}

FLevelDirections::FFourDirections FAimedSupport::LeavingDirections() const
{
	if (!bIsWall)
	{
		return LevelAxes();
	}
	const FVector LevelX = FLevelDirections::LevelPart(Block.GetUnitAxis(EAxis::X));
	return FLevelDirections::FFourDirections{LevelX, -LevelX};
}

FVector FAimedSupport::GridPointNearAim(double GridStep) const
{
	const FVector LocalAim = Block.InverseTransformPosition(FVector(Hit.ImpactPoint));
	const FVector LocalGridPoint(FMath::GridSnap(LocalAim.X, GridStep), FMath::GridSnap(LocalAim.Y, GridStep), LocalAim.Z);
	return Block.TransformPosition(LocalGridPoint);
}

FVector FAimedSupport::LeavingDirectionNearAim() const
{
	const FLevelDirections::FFourDirections Directions = LeavingDirections();
	return Directions[FLevelDirections::IndexOfMostAligned(Directions, FVector(Hit.ImpactPoint) - GetLocation())];
}

double FAimedSupport::OffsetNearAimAlong(const FVector& Axis, double PieceExtent, double GridStep) const
{
	const double Room = FMath::Max(0.5 * (SizeAlong(Axis) - PieceExtent), 0.0);
	return FMath::Clamp(FVector::DotProduct(GridPointNearAim(GridStep) - GetLocation(), Axis), -Room, Room);
}

bool FAimedSupport::RunsAlongLocalX(const FVector& Direction) const
{
	const FVector LevelX = FLevelDirections::LevelPart(Block.GetUnitAxis(EAxis::X));
	const FVector LevelY = FLevelDirections::LevelPart(Block.GetUnitAxis(EAxis::Y));
	return FMath::Abs(FVector::DotProduct(LevelX, Direction)) >= FMath::Abs(FVector::DotProduct(LevelY, Direction));
}

double FAimedSupport::SizeAlong(const FVector& Direction) const
{
	return RunsAlongLocalX(Direction) ? BlockSize.X : BlockSize.Y;
}

double FAimedSupport::RampTopTilt(const FVector& Direction) const
{
	const FVector Normal = FVector(Hit.ImpactNormal).GetSafeNormal();
	const double MeasuredTilt = FMath::Atan2(FVector::DotProduct(Normal, Direction), Normal.Z);
	const double DesignedTilt = FMath::Atan2(static_cast<double>(FoundationDefaults().mElevation), FMath::Max(SizeAlong(Direction), 1.0));

	const bool bIsSloped = FMath::Abs(MeasuredTilt) > FMath::DegreesToRadians(1.0);
	const bool bIsNearDesignedTilt = FMath::Abs(FMath::Abs(MeasuredTilt) - DesignedTilt) < FMath::DegreesToRadians(0.5);
	if (bIsSloped && bIsNearDesignedTilt)
	{
		return FMath::Sign(MeasuredTilt) * DesignedTilt;
	}
	if (FMath::Abs(MeasuredTilt) <= FMath::DegreesToRadians(0.05))
	{
		return 0.0;
	}
	return MeasuredTilt;
}

TOptional<FSupportEdge> FAimedSupport::EdgeFacing(const FVector& Direction, bool bFarEdge) const
{
	const FVector AxisX = Block.GetUnitAxis(EAxis::X);
	const FVector AxisY = Block.GetUnitAxis(EAxis::Y);
	const FVector AxisZ = Block.GetUnitAxis(EAxis::Z);
	const bool bAlongX = RunsAlongLocalX(Direction);
	if (bIsWall && !bAlongX)
	{
		return {};
	}
	const FVector AcrossAxis = bAlongX ? AxisY : AxisX;
	const double Alignment = FVector::DotProduct(FLevelDirections::LevelPart(bAlongX ? AxisX : AxisY), Direction);
	if (FMath::Abs(Alignment) < 0.999 || FMath::Abs(AcrossAxis.Z) > 0.02 || AxisZ.Z < 0.5)
	{
		return {};
	}

	const FVector AlongAxis = (bAlongX ? AxisX : AxisY) * FMath::Sign(Alignment);
	const double EdgeOffset = SizeAlong(Direction) * (bFarEdge ? 0.5 : -0.5);

	if (IsRamp())
	{
		const FVector Normal = FVector(Hit.ImpactNormal).GetSafeNormal();
		const bool bSlopesAcross = FMath::Abs(FVector::DotProduct(Normal, FLevelDirections::RightOf(Direction))) > 0.02;
		if (!Hit.bBlockingHit || Normal.Z < 0.5 || bSlopesAcross)
		{
			return {};
		}
		const double Tilt = RampTopTilt(Direction);
		const FVector Edge = Block.GetLocation() + AlongAxis * EdgeOffset;
		const FVector ImpactPoint(Hit.ImpactPoint);
		const double TopHeight = ImpactPoint.Z - FMath::Tan(Tilt) * FVector::DotProduct(Edge - ImpactPoint, Direction);
		return FSupportEdge{FVector(Edge.X, Edge.Y, TopHeight), Tilt, 0.0};
	}

	const FVector TopEdge = Block.GetLocation() + AxisZ * (0.5 * BlockSize.Z) + AlongAxis * EdgeOffset;
	const double Tilt = FMath::Atan2(-AlongAxis.Z, FVector(AlongAxis.X, AlongAxis.Y, 0.0).Size());
	return FSupportEdge{TopEdge, Tilt, Tilt};
}
