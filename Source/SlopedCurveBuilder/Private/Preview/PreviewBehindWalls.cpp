#include "Preview/PreviewBehindWalls.h"
#include "Components/MeshComponent.h"
#include "Config/BuilderConfig.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace PreviewBehindWallsLook
{
	const TCHAR *const MaterialPath = TEXT("/SlopedCurveBuilder/Preview/M_PreviewBehindWalls.M_PreviewBehindWalls");
	const FName OpacityParameter(TEXT("Opacity"));
}

TStrongObjectPtr<UMaterialInstanceDynamic> &FPreviewBehindWalls::LoadedMaterial()
{
	static TStrongObjectPtr<UMaterialInstanceDynamic> Material;
	return Material;
}

UMaterialInstanceDynamic *FPreviewBehindWalls::LoadMaterial()
{
	TStrongObjectPtr<UMaterialInstanceDynamic> &Material = LoadedMaterial();
	if (!Material.IsValid())
	{
		if (UMaterialInterface *Base = LoadObject<UMaterialInterface>(nullptr, PreviewBehindWallsLook::MaterialPath))
		{
			Material.Reset(UMaterialInstanceDynamic::Create(Base, GetTransientPackage()));
		}
	}
	return Material.Get();
}

void FPreviewBehindWalls::ShowOn(AActor &Hologram)
{
	if (!FBuilderConfig::ShowsPreviewBehindWalls())
	{
		RemoveFrom(Hologram);
		return;
	}
	UMaterialInstanceDynamic *BehindWalls = LoadMaterial();
	if (!BehindWalls)
	{
		return;
	}
	BehindWalls->SetScalarParameterValue(PreviewBehindWallsLook::OpacityParameter, FBuilderConfig::PreviewBehindWallsOpacity());
	TInlineComponentArray<UMeshComponent *> Meshes(&Hologram);
	for (UMeshComponent *Mesh : Meshes)
	{
		if (Mesh && Mesh->GetOverlayMaterial() != BehindWalls)
		{
			Mesh->SetOverlayMaterial(BehindWalls);
		}
	}
}

void FPreviewBehindWalls::RemoveFrom(AActor &Hologram)
{
	const UMaterialInstanceDynamic *BehindWalls = LoadedMaterial().Get();
	if (!BehindWalls)
	{
		return;
	}
	TInlineComponentArray<UMeshComponent *> Meshes(&Hologram);
	for (UMeshComponent *Mesh : Meshes)
	{
		if (Mesh && Mesh->GetOverlayMaterial() == BehindWalls)
		{
			Mesh->SetOverlayMaterial(nullptr);
		}
	}
}
