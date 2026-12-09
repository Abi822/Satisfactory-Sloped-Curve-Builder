#include "Pieces/AimedFoundation.h"
#include "AbstractInstanceManager.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "FGLightweightBuildableSubsystem.h"
#include "InstanceData.h"
#include "Pieces/FoundationTypes.h"

FAimedFoundation::FAimedFoundation(UClass* InBuildableClass, const FTransform& InTransform, const FHitResult& InHit)
	: BuildableClass(InBuildableClass)
	, Transform(InTransform)
	, Hit(InHit)
{
}

TOptional<FAimedFoundation> FAimedFoundation::FromHit(const FHitResult& Hit)
{
	if (!Hit.bBlockingHit)
	{
		return {};
	}
	if (const AFGBuildableFoundation* FoundationActor = Cast<AFGBuildableFoundation>(Hit.GetActor()))
	{
		return FAimedFoundation(FoundationActor->GetClass(), FoundationActor->GetActorTransform(), Hit);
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
	if (!FFoundationTypes::IsFoundation(InstanceClass))
	{
		return {};
	}
	return FAimedFoundation(InstanceClass, LightweightInstance.GetBuildableTransform(), Hit);
}

const AFGBuildableFoundation& FAimedFoundation::Defaults() const
{
	return *GetDefault<AFGBuildableFoundation>(BuildableClass);
}

bool FAimedFoundation::IsRamp() const
{
	return FFoundationTypes::IsRamp(BuildableClass);
}

bool FAimedFoundation::IsAimedAtTop() const
{
	return Hit.ImpactNormal.Z > 0.5;
}

FLevelDirections::FFourDirections FAimedFoundation::LevelAxes() const
{
	const FVector LevelX = FLevelDirections::LevelPart(Transform.GetUnitAxis(EAxis::X));
	const FVector LevelY = FLevelDirections::LevelPart(Transform.GetUnitAxis(EAxis::Y));
	return FLevelDirections::FFourDirections{LevelX, -LevelX, LevelY, -LevelY};
}

FVector FAimedFoundation::GridPointNearAim(double GridStep) const
{
	const FVector LocalAim = Transform.InverseTransformPosition(FVector(Hit.ImpactPoint));
	const FVector LocalGridPoint(FMath::GridSnap(LocalAim.X, GridStep), FMath::GridSnap(LocalAim.Y, GridStep), LocalAim.Z);
	return Transform.TransformPosition(LocalGridPoint);
}

bool FAimedFoundation::RunsAlongLocalX(const FVector& Direction) const
{
	const FVector LevelX = FLevelDirections::LevelPart(Transform.GetUnitAxis(EAxis::X));
	const FVector LevelY = FLevelDirections::LevelPart(Transform.GetUnitAxis(EAxis::Y));
	return FMath::Abs(FVector::DotProduct(LevelX, Direction)) >= FMath::Abs(FVector::DotProduct(LevelY, Direction));
}

double FAimedFoundation::SizeAlong(const FVector& Direction) const
{
	const FVector Scale = Transform.GetScale3D();
	return RunsAlongLocalX(Direction)
		? Defaults().mWidth * FMath::Abs(Scale.X)
		: Defaults().mDepth * FMath::Abs(Scale.Y);
}

double FAimedFoundation::RampTopTilt(const FVector& Direction) const
{
	const FVector Normal = FVector(Hit.ImpactNormal).GetSafeNormal();
	const double MeasuredTilt = FMath::Atan2(FVector::DotProduct(Normal, Direction), Normal.Z);
	const double DesignedTilt = FMath::Atan2(static_cast<double>(Defaults().mElevation), FMath::Max(SizeAlong(Direction), 1.0));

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

TOptional<FFoundationEdge> FAimedFoundation::EdgeFacing(const FVector& Direction, bool bFarEdge) const
{
	const FVector AxisX = Transform.GetUnitAxis(EAxis::X);
	const FVector AxisY = Transform.GetUnitAxis(EAxis::Y);
	const FVector AxisZ = Transform.GetUnitAxis(EAxis::Z);
	const bool bAlongX = RunsAlongLocalX(Direction);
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
		const FVector Edge = Transform.GetLocation() + AlongAxis * EdgeOffset;
		const FVector ImpactPoint(Hit.ImpactPoint);
		const double TopHeight = ImpactPoint.Z - FMath::Tan(Tilt) * FVector::DotProduct(Edge - ImpactPoint, Direction);
		return FFoundationEdge{FVector(Edge.X, Edge.Y, TopHeight), Tilt, 0.0};
	}

	const double HalfHeight = 0.5 * Defaults().mHeight * FMath::Abs(Transform.GetScale3D().Z);
	const FVector TopEdge = Transform.GetLocation() + AxisZ * HalfHeight + AlongAxis * EdgeOffset;
	const double Tilt = FMath::Atan2(-AlongAxis.Z, FVector(AlongAxis.X, AlongAxis.Y, 0.0).Size());
	return FFoundationEdge{TopEdge, Tilt, Tilt};
}
