#include "Placement/PreviewBehindWalls.h"

#include "Components/MeshComponent.h"
#include "Config/BuilderConfig.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace PreviewBehindWallsLook
{
	const TCHAR* const MaterialPath = TEXT("/SmoothSlopeBuilder/Preview/M_PreviewBehindWalls.M_PreviewBehindWalls");
	const FName OpacityParameter(TEXT("Opacity"));
}

UMaterialInstanceDynamic* FPreviewBehindWalls::Material()
{
	static TStrongObjectPtr<UMaterialInstanceDynamic> Tinted;
	if (!Tinted.IsValid())
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, PreviewBehindWallsLook::MaterialPath);
		if (!Base)
		{
			return nullptr;
		}
		Tinted.Reset(UMaterialInstanceDynamic::Create(Base, GetTransientPackage()));
	}
	return Tinted.Get();
}

void FPreviewBehindWalls::ShowOn(AActor& Hologram)
{
	if (!FBuilderConfig::ShowsPreviewBehindWalls())
	{
		RemoveFrom(Hologram);
		return;
	}
	UMaterialInstanceDynamic* BehindWalls = Material();
	if (!BehindWalls)
	{
		return;
	}
	BehindWalls->SetScalarParameterValue(PreviewBehindWallsLook::OpacityParameter, FBuilderConfig::PreviewBehindWallsOpacity());
	TInlineComponentArray<UMeshComponent*> Meshes(&Hologram);
	for (UMeshComponent* Mesh : Meshes)
	{
		if (Mesh && Mesh->GetOverlayMaterial() != BehindWalls)
		{
			Mesh->SetOverlayMaterial(BehindWalls);
		}
	}
}

void FPreviewBehindWalls::RemoveFrom(AActor& Hologram)
{
	UMaterialInstanceDynamic* BehindWalls = Material();
	TInlineComponentArray<UMeshComponent*> Meshes(&Hologram);
	for (UMeshComponent* Mesh : Meshes)
	{
		if (Mesh && BehindWalls && Mesh->GetOverlayMaterial() == BehindWalls)
		{
			Mesh->SetOverlayMaterial(nullptr);
		}
	}
}
