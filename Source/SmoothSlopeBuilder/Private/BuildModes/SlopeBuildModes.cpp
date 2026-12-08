#include "BuildModes/SlopeBuildModes.h"

#include "Hologram/FGHologram.h"

const TArray<TSubclassOf<USlopeBuilderBuildMode>>& USlopeBuilderBuildMode::All()
{
	static const TArray<TSubclassOf<USlopeBuilderBuildMode>> BuildModes = {
		USmoothSlopeBuildMode::StaticClass(),
		USmoothSlope2WideBuildMode::StaticClass(),
		USmoothSlope3WideBuildMode::StaticClass(),
		USmoothSlope4WideBuildMode::StaticClass(),
		USmoothBridgeBuildMode::StaticClass(),
	};
	return BuildModes;
}

const USlopeBuilderBuildMode* USlopeBuilderBuildMode::ActiveOn(const AFGHologram& Hologram)
{
	for (const TSubclassOf<USlopeBuilderBuildMode>& BuildMode : All())
	{
		if (Hologram.IsCurrentBuildMode(BuildMode))
		{
			return GetDefault<USlopeBuilderBuildMode>(BuildMode);
		}
	}
	return nullptr;
}

void USlopeBuilderBuildMode::Configure(int32 InLaneCount, bool bInBuildsBridge, const FText& DisplayName)
{
	LaneCount = InLaneCount;
	bBuildsBridge = bInBuildsBridge;
	mDisplayName = DisplayName;
}

USmoothSlopeBuildMode::USmoothSlopeBuildMode()
{
	Configure(1, false, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope", "Smooth Slope"));
}

USmoothSlope2WideBuildMode::USmoothSlope2WideBuildMode()
{
	Configure(2, false, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope2Wide", "Smooth Slope (2 wide)"));
}

USmoothSlope3WideBuildMode::USmoothSlope3WideBuildMode()
{
	Configure(3, false, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope3Wide", "Smooth Slope (3 wide)"));
}

USmoothSlope4WideBuildMode::USmoothSlope4WideBuildMode()
{
	Configure(4, false, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope4Wide", "Smooth Slope (4 wide)"));
}

USmoothBridgeBuildMode::USmoothBridgeBuildMode()
{
	Configure(1, true, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothBridge", "Smooth Bridge"));
}
