#include "BuildModes/SlopeBuildModes.h"

#include "Hologram/FGHologram.h"

const TArray<TSubclassOf<USlopeBuilderBuildMode>>& USlopeBuilderBuildMode::All()
{
	static const TArray<TSubclassOf<USlopeBuilderBuildMode>> BuildModes = {
		USmoothSlopeBuildMode::StaticClass(),
		USmoothSlope2WideBuildMode::StaticClass(),
		USmoothSlope3WideBuildMode::StaticClass(),
		USmoothSlope4WideBuildMode::StaticClass(),
		USmoothTurnBuildMode::StaticClass(),
		USmoothTurn2WideBuildMode::StaticClass(),
		USmoothTurn3WideBuildMode::StaticClass(),
		USmoothTurn4WideBuildMode::StaticClass(),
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

void USlopeBuilderBuildMode::Configure(int32 InLaneCount, EBuildKind InKind, const FText& DisplayName)
{
	LaneCount = InLaneCount;
	Kind = InKind;
	mDisplayName = DisplayName;
}

USmoothSlopeBuildMode::USmoothSlopeBuildMode()
{
	Configure(1, EBuildKind::SmoothSlope, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope", "Smooth Slope"));
}

USmoothSlope2WideBuildMode::USmoothSlope2WideBuildMode()
{
	Configure(2, EBuildKind::SmoothSlope, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope2Wide", "Smooth Slope (2 wide)"));
}

USmoothSlope3WideBuildMode::USmoothSlope3WideBuildMode()
{
	Configure(3, EBuildKind::SmoothSlope, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope3Wide", "Smooth Slope (3 wide)"));
}

USmoothSlope4WideBuildMode::USmoothSlope4WideBuildMode()
{
	Configure(4, EBuildKind::SmoothSlope, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothSlope4Wide", "Smooth Slope (4 wide)"));
}

USmoothTurnBuildMode::USmoothTurnBuildMode()
{
	Configure(1, EBuildKind::SmoothTurn, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothTurn", "Smooth Turn"));
}

USmoothTurn2WideBuildMode::USmoothTurn2WideBuildMode()
{
	Configure(2, EBuildKind::SmoothTurn, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothTurn2Wide", "Smooth Turn (2 wide)"));
}

USmoothTurn3WideBuildMode::USmoothTurn3WideBuildMode()
{
	Configure(3, EBuildKind::SmoothTurn, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothTurn3Wide", "Smooth Turn (3 wide)"));
}

USmoothTurn4WideBuildMode::USmoothTurn4WideBuildMode()
{
	Configure(4, EBuildKind::SmoothTurn, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothTurn4Wide", "Smooth Turn (4 wide)"));
}

USmoothBridgeBuildMode::USmoothBridgeBuildMode()
{
	Configure(1, EBuildKind::SmoothBridge, NSLOCTEXT("SmoothSlopeBuilder", "BuildMode.SmoothBridge", "Smooth Bridge"));
}
