#include "Placement/FoundationTypes.h"

#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableRamp.h"

bool FFoundationTypes::IsFoundation(const UClass* BuildableClass)
{
	return BuildableClass && BuildableClass->IsChildOf(AFGBuildableFoundation::StaticClass());
}

bool FFoundationTypes::IsRamp(const UClass* BuildableClass)
{
	return BuildableClass && BuildableClass->IsChildOf(AFGBuildableRamp::StaticClass());
}
