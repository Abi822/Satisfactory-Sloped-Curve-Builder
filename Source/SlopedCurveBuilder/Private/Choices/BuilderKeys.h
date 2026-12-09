#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class FBuilderChoices;
class FBuildPiece;

class FBuilderKeys
{
public:
	static FBuilderKeys& Local();
	static bool IsBendKeyHeld(const APlayerController& Controller);

	void Poll(const APlayerController& Controller, bool bHologramIsLocked, const FBuildPiece& Piece, FBuilderChoices& Choices);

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
	FPressDetector SidePress;
	FPressDetector FlipPress;
	uint64 LastPolledFrame = 0;
};
