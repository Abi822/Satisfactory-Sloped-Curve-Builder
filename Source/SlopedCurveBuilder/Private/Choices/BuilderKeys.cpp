#include "Choices/BuilderKeys.h"
#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"
#include "GameFramework/PlayerController.h"
#include "Pieces/BuildPiece.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

FBuilderKeys &FBuilderKeys::Local()
{
	static FBuilderKeys Keys;
	return Keys;
}

bool FBuilderKeys::IsBendKeyHeld(const APlayerController &Controller)
{
	return Controller.IsInputKeyDown(FBuilderConfig::BendKey()) || IsCapsLockHeldOnKeyboard();
}

bool FBuilderKeys::IsCapsLockHeldOnKeyboard()
{
#if PLATFORM_WINDOWS
	return FBuilderConfig::BendKey() == EKeys::CapsLock && (::GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0;
#else
	return false;
#endif
}

int32 FBuilderKeys::WheelStepsThisFrame(const APlayerController &Controller)
{
	const int32 StepsUp = Controller.WasInputKeyJustPressed(EKeys::MouseScrollUp) ? 1 : 0;
	const int32 StepsDown = Controller.WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : 0;
	return StepsUp - StepsDown;
}

bool FBuilderKeys::FPressDetector::WasPressed(const APlayerController &Controller, const FKey &Key)
{
	const bool bIsDown = Controller.IsInputKeyDown(Key);
	const bool bPressed = bIsDown && !bWasDown;
	bWasDown = bIsDown;
	return bPressed;
}

FBuilderKeys::FPressedKeys FBuilderKeys::ReadPressedKeys(const APlayerController &Controller)
{
	FPressedKeys Pressed;
	Pressed.bShape = ShapePress.WasPressed(Controller, FBuilderConfig::ShapeKey());
	Pressed.bWider = WiderPress.WasPressed(Controller, FBuilderConfig::WiderKey());
	Pressed.bNarrower = NarrowerPress.WasPressed(Controller, FBuilderConfig::NarrowerKey());
	Pressed.bPlacement = PlacementPress.WasPressed(Controller, FBuilderConfig::PlacementKey());
	Pressed.bSide = SidePress.WasPressed(Controller, FBuilderConfig::SideKey());
	Pressed.bFlip = FlipPress.WasPressed(Controller, FBuilderConfig::FlipKey());
	return Pressed;
}

void FBuilderKeys::Apply(const FPressedKeys &Pressed, const FBuildPiece &Piece, FBuilderChoices &Choices)
{
	if (Pressed.bShape)
	{
		Choices.NextShape(Piece);
	}
	const EBuildShape Shape = Choices.ShapeFor(Piece);
	if (Pressed.bPlacement && FBuilderChoices::HasPlacement(Shape))
	{
		Choices.TogglePlacement(Shape);
	}
	if (Pressed.bSide && FBuilderChoices::HasPlacement(Shape) && Piece.IsWall())
	{
		Choices.ToggleOnItsSide(Shape);
	}
	if (Pressed.bFlip && FBuilderChoices::CanFlip(Shape) && !Choices.IsHorizontal(Shape))
	{
		Choices.ToggleFlip(Shape);
	}
	if (Pressed.bWider)
	{
		Choices.ChangeWidth(1);
	}
	if (Pressed.bNarrower)
	{
		Choices.ChangeWidth(-1);
	}
}

void FBuilderKeys::Poll(const APlayerController &Controller, bool bHologramIsLocked, const FBuildPiece &Piece, FBuilderChoices &Choices)
{
	if (LastPolledFrame == GFrameCounter)
	{
		return;
	}
	const bool bMissedFrames = LastPolledFrame + 1 < GFrameCounter;
	LastPolledFrame = GFrameCounter;

	const EBuildShape Shape = Choices.ShapeFor(Piece);
	if (FBuilderChoices::HasBend(Shape) && IsBendKeyHeld(Controller))
	{
		Choices.ChangeBend(Shape, WheelStepsThisFrame(Controller));
	}

	const FPressedKeys Pressed = ReadPressedKeys(Controller);
	if (!bMissedFrames && !bHologramIsLocked)
	{
		Apply(Pressed, Piece, Choices);
	}
}
