#include "Preview/HologramPreview.h"

#include "Hologram/FGBuildableHologram.h"
#include "Preview/PreviewBehindWalls.h"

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
	if (!bAlreadyShown)
	{
		Hologram.ClearZoopInstances();
		for (const FTransform& RelativeTransform : RelativeTransforms)
		{
			Hologram.GenerateZoopInstance(RelativeTransform);
		}
	}
	FPreviewBehindWalls::ShowOn(Hologram);
}

void FHologramPreview::Clear(AFGBuildableHologram& Hologram)
{
	if (Hologram.GetZoopInstanceTransforms().Num() > 0)
	{
		Hologram.ClearZoopInstances();
	}
	FPreviewBehindWalls::RemoveFrom(Hologram);
}
