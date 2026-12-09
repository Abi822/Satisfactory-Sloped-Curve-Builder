#include "Pieces/WallTypes.h"
#include "Buildables/FGBuildableWall.h"

const AFGBuildableWall *FWallTypes::StraightWallDefaults(const UClass *BuildableClass)
{
	if (!BuildableClass || !BuildableClass->IsChildOf(AFGBuildableWall::StaticClass()))
	{
		return nullptr;
	}
	const AFGBuildableWall *Defaults = GetDefault<AFGBuildableWall>(const_cast<UClass *>(BuildableClass));
	if (!Defaults)
	{
		return nullptr;
	}
	const bool bIsStraight = FMath::IsNearlyZero(Defaults->mElevation, 1.f) && FMath::IsNearlyZero(Defaults->mAngularDepth, 1.f);
	const bool bHasUsableSize = Defaults->mWidth >= 50.f && Defaults->mHeight >= 50.f && Thickness(*Defaults) >= 1.0;
	return bIsStraight && bHasUsableSize ? Defaults : nullptr;
}

double FWallTypes::Thickness(const AFGBuildableWall &Defaults)
{
	return Defaults.GetCombinedClearanceBox().GetSize().X;
}
