#include "Placement/FoundationTypes.h"

#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableRamp.h"
#include "Hologram/FGFoundationHologram.h"

const AFGBuildableFoundation* FFoundationTypes::SquareFoundationDefaults(const UClass* BuildableClass)
{
	if (!IsFoundation(BuildableClass) || IsRamp(BuildableClass))
	{
		return nullptr;
	}
	const AFGBuildableFoundation* Defaults = GetDefault<AFGBuildableFoundation>(const_cast<UClass*>(BuildableClass));
	const bool bIsSquareAndFlat = Defaults
		&& Defaults->mWidth >= 50.f
		&& FMath::IsNearlyEqual(Defaults->mWidth, Defaults->mDepth, 1.f)
		&& FMath::IsNearlyZero(Defaults->mElevation, 1.f);
	return bIsSquareAndFlat ? Defaults : nullptr;
}

bool FFoundationTypes::IsFoundation(const UClass* BuildableClass)
{
	return BuildableClass && BuildableClass->IsChildOf(AFGBuildableFoundation::StaticClass());
}

bool FFoundationTypes::IsRamp(const UClass* BuildableClass)
{
	return BuildableClass && BuildableClass->IsChildOf(AFGBuildableRamp::StaticClass());
}

bool FFoundationTypes::IsEligibleHologram(const AFGHologram* Hologram)
{
	return Hologram
		&& Hologram->IsA<AFGFoundationHologram>()
		&& !Hologram->GetParentHologram()
		&& SquareFoundationDefaults(Hologram->GetBuildClass()) != nullptr;
}

FFoundationDimensions FFoundationTypes::DimensionsBuiltBy(const AFGHologram& Hologram)
{
	FFoundationDimensions Dimensions;
	if (const AFGBuildableFoundation* Defaults = SquareFoundationDefaults(Hologram.GetBuildClass()))
	{
		Dimensions.Size = Defaults->mWidth;
		Dimensions.Height = Defaults->mHeight;
	}
	return Dimensions;
}
