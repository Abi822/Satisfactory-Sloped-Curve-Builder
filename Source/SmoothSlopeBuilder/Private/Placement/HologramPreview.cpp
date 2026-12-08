#include "Placement/HologramPreview.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Hologram/FGBuildableHologram.h"

void FHologramPreview::Show(AFGBuildableHologram& Hologram, TConstArrayView<FTransform> WorldTransforms)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	TArray<FTransform> RelativeTransforms;
	RelativeTransforms.Reserve(WorldTransforms.Num());
	for (const FTransform& WorldTransform : WorldTransforms)
	{
		RelativeTransforms.Add(WorldTransform.GetRelativeTransform(HologramTransform));
	}

	const TArray<FTransform>& ShownTransforms = Hologram.GetZoopInstanceTransforms();
	bool bAlreadyShown = ShownTransforms.Num() == RelativeTransforms.Num();
	for (int32 Index = 0; bAlreadyShown && Index < RelativeTransforms.Num(); ++Index)
	{
		bAlreadyShown = ShownTransforms[Index].Equals(RelativeTransforms[Index], 0.01);
	}
	if (bAlreadyShown)
	{
		return;
	}

	Hologram.ClearZoopInstances();
	for (const FTransform& RelativeTransform : RelativeTransforms)
	{
		Hologram.GenerateZoopInstance(RelativeTransform);
	}
}

void FHologramPreview::Clear(AFGBuildableHologram& Hologram)
{
	if (Hologram.GetZoopInstanceTransforms().Num() > 0)
	{
		Hologram.ClearZoopInstances();
	}
}

void FHiddenHologramMeshes::Hide(AFGHologram& Hologram)
{
	TInlineComponentArray<UStaticMeshComponent*> Meshes(&Hologram);
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		const bool bIsPreviewInstance = Mesh && Mesh->IsA<UInstancedStaticMeshComponent>();
		if (Mesh && !bIsPreviewInstance && Mesh->IsVisible())
		{
			Mesh->SetVisibility(false, false);
			HiddenMeshes.AddUnique(Mesh);
		}
	}
}

void FHiddenHologramMeshes::Restore()
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& HiddenMesh : HiddenMeshes)
	{
		if (UStaticMeshComponent* Mesh = HiddenMesh.Get())
		{
			Mesh->SetVisibility(true, false);
		}
	}
	HiddenMeshes.Reset();
}
