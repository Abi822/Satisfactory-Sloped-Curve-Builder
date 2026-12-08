#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGHologramBuildModeDescriptor.h"
#include "SlopeBuildModes.generated.h"

class AFGHologram;

UCLASS(Abstract)
class USlopeBuilderBuildMode : public UFGHologramBuildModeDescriptor
{
	GENERATED_BODY()

public:
	int32 LaneCount = 1;
	bool bBuildsBridge = false;

	static const TArray<TSubclassOf<USlopeBuilderBuildMode>>& All();
	static const USlopeBuilderBuildMode* ActiveOn(const AFGHologram& Hologram);

protected:
	void Configure(int32 InLaneCount, bool bInBuildsBridge, const FText& DisplayName);
};

UCLASS()
class USmoothSlopeBuildMode : public USlopeBuilderBuildMode
{
	GENERATED_BODY()

public:
	USmoothSlopeBuildMode();
};

UCLASS()
class USmoothSlope2WideBuildMode : public USlopeBuilderBuildMode
{
	GENERATED_BODY()

public:
	USmoothSlope2WideBuildMode();
};

UCLASS()
class USmoothSlope3WideBuildMode : public USlopeBuilderBuildMode
{
	GENERATED_BODY()

public:
	USmoothSlope3WideBuildMode();
};

UCLASS()
class USmoothSlope4WideBuildMode : public USlopeBuilderBuildMode
{
	GENERATED_BODY()

public:
	USmoothSlope4WideBuildMode();
};

UCLASS()
class USmoothBridgeBuildMode : public USlopeBuilderBuildMode
{
	GENERATED_BODY()

public:
	USmoothBridgeBuildMode();
};
