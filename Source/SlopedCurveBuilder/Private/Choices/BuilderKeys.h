#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class FBuilderChoices;
class FBuildPiece;

class FBuilderKeys
{
public:
	static FBuilderKeys &Local();
	static bool IsBendKeyHeld(const APlayerController &Controller);

	void Poll(const APlayerController &Controller, bool bHologramIsLocked, const FBuildPiece &Piece, FBuilderChoices &Choices);

private:
	class FPressDetector
	{
	public:
		bool WasPressed(const APlayerController &Controller, const FKey &Key);

	private:
		bool bWasDown = true;
	};

	struct FPressedKeys
	{
		bool bShape = false;
		bool bWider = false;
		bool bNarrower = false;
		bool bPlacement = false;
		bool bSide = false;
		bool bFlip = false;
	};

	static bool IsCapsLockHeldOnKeyboard();
	static int32 WheelStepsThisFrame(const APlayerController &Controller);
	static void Apply(const FPressedKeys &Pressed, const FBuildPiece &Piece, FBuilderChoices &Choices);
	FPressedKeys ReadPressedKeys(const APlayerController &Controller);

	FPressDetector ShapePress;
	FPressDetector WiderPress;
	FPressDetector NarrowerPress;
	FPressDetector PlacementPress;
	FPressDetector SidePress;
	FPressDetector FlipPress;
	uint64 LastPolledFrame = 0;
};
