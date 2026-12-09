#include "Preview/HiddenHologramMeshes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Hologram/FGHologram.h"

void FHiddenHologramMeshes::Hide(AFGHologram &Hologram)
{
	TInlineComponentArray<UStaticMeshComponent *> Meshes(&Hologram);
	for (UStaticMeshComponent *Mesh : Meshes)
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
	for (const TWeakObjectPtr<UStaticMeshComponent> &HiddenMesh : HiddenMeshes)
	{
		if (UStaticMeshComponent *Mesh = HiddenMesh.Get())
		{
			Mesh->SetVisibility(true, false);
		}
	}
	HiddenMeshes.Reset();
}
