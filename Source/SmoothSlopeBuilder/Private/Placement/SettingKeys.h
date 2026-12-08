#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AFGHologram;
class APlayerController;
class FBuilderSettings;
class FBuildPiece;

class FSettingKeys
{
public:
	static FSettingKeys& Local();
	static APlayerController* LocalControllerOf(const AFGHologram& Hologram);
	static bool IsBendKeyHeld(const APlayerController& Controller);

	void Poll(const APlayerController& Controller, bool bHologramIsLocked, const FBuildPiece& Piece, FBuilderSettings& Settings);

private:
	static bool IsCapsLockHeldOnKeyboard();
	static int32 WheelStepsThisFrame(const APlayerController& Controller);

	class FPressDetector
	{
	public:
		bool WasPressed(const APlayerController& Controller, const FKey& Key);

	private:
		bool bWasDown = true;
	};

	FPressDetector ShapePress;
	FPressDetector WiderPress;
	FPressDetector NarrowerPress;
	FPressDetector PlacementPress;
	FPressDetector FlipPress;
	uint64 LastPolledFrame = 0;
};
