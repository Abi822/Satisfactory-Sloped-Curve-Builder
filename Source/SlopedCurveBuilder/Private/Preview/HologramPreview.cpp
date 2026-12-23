#include "Preview/HologramPreview.h"
#include "Hologram/FGBuildableHologram.h"
#include "Preview/PreviewBehindWalls.h"

void FHologramPreview::Show(AFGBuildableHologram &Hologram, TConstArrayView<FTransform> WorldTransforms)
{
	const FTransform HologramTransform = Hologram.GetActorTransform();
	TArray<FTransform> RelativeTransforms;
	RelativeTransforms.Reserve(WorldTransforms.Num());
	for (const FTransform &WorldTransform : WorldTransforms)
	{
		RelativeTransforms.Add(WorldTransform.GetRelativeTransform(HologramTransform));
	}

	if (!AlreadyShows(Hologram, RelativeTransforms))
	{
		Hologram.ClearZoopInstances();
		for (const FTransform &RelativeTransform : RelativeTransforms)
		{
			Hologram.GenerateZoopInstance(RelativeTransform);
		}
	}
	FPreviewBehindWalls::ShowOn(Hologram);
}

bool FHologramPreview::AlreadyShows(const AFGBuildableHologram &Hologram, TConstArrayView<FTransform> RelativeTransforms)
{
	const TArray<FTransform> &Shown = Hologram.GetZoopInstanceTransforms();
	if (Shown.Num() != RelativeTransforms.Num())
	{
		return false;
	}
	for (int32 Index = 0; Index < Shown.Num(); ++Index)
	{
		if (!Shown[Index].Equals(RelativeTransforms[Index], 0.01))
		{
			return false;
		}
	}
	return true;
}

void FHologramPreview::Clear(AFGBuildableHologram &Hologram)
{
	if (Hologram.GetZoopInstanceTransforms().Num() > 0)
	{
		Hologram.ClearZoopInstances();
	}
	FPreviewBehindWalls::RemoveFrom(Hologram);
}
