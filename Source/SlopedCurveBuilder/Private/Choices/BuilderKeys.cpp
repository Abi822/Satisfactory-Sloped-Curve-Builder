#include "Choices/BuilderKeys.h"
#include "Choices/BuilderChoices.h"
#include "Config/BuilderConfig.h"
#include "GameFramework/PlayerController.h"
#include "Pieces/BuildPiece.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

FBuilderKeys& FBuilderKeys::Local()
{
	static FBuilderKeys Keys;
	return Keys;
}

bool FBuilderKeys::IsBendKeyHeld(const APlayerController& Controller)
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

int32 FBuilderKeys::WheelStepsThisFrame(const APlayerController& Controller)
{
	const int32 StepsUp = Controller.WasInputKeyJustPressed(EKeys::MouseScrollUp) ? 1 : 0;
	const int32 StepsDown = Controller.WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : 0;
	return StepsUp - StepsDown;
}

bool FBuilderKeys::FPressDetector::WasPressed(const APlayerController& Controller, const FKey& Key)
{
	const bool bIsDown = Controller.IsInputKeyDown(Key);
	const bool bPressed = bIsDown && !bWasDown;
	bWasDown = bIsDown;
	return bPressed;
}

void FBuilderKeys::Poll(const APlayerController& Controller, bool bHologramIsLocked, const FBuildPiece& Piece, FBuilderChoices& Choices)
{
	if (LastPolledFrame == GFrameCounter)
	{
		return;
	}
	const bool bMissedFrames = LastPolledFrame + 1 < GFrameCounter;
	LastPolledFrame = GFrameCounter;

	const EBuildShape ShapeBeforeKeys = Choices.ShapeFor(Piece);
	if (FBuilderChoices::HasBend(ShapeBeforeKeys) && IsBendKeyHeld(Controller))
	{
		Choices.ChangeBend(ShapeBeforeKeys, WheelStepsThisFrame(Controller));
	}

	const bool bShapePressed = ShapePress.WasPressed(Controller, FBuilderConfig::ShapeKey());
	const bool bWiderPressed = WiderPress.WasPressed(Controller, FBuilderConfig::WiderKey());
	const bool bNarrowerPressed = NarrowerPress.WasPressed(Controller, FBuilderConfig::NarrowerKey());
	const bool bPlacementPressed = PlacementPress.WasPressed(Controller, FBuilderConfig::PlacementKey());
	const bool bSidePressed = SidePress.WasPressed(Controller, FBuilderConfig::SideKey());
	const bool bFlipPressed = FlipPress.WasPressed(Controller, FBuilderConfig::FlipKey());
	if (bMissedFrames || bHologramIsLocked)
	{
		return;
	}
	if (bShapePressed)
	{
		Choices.NextShape(Piece);
	}
	const EBuildShape Shape = Choices.ShapeFor(Piece);
	if (bPlacementPressed && FBuilderChoices::HasPlacement(Shape))
	{
		Choices.TogglePlacement(Shape);
	}
	if (bSidePressed && FBuilderChoices::HasPlacement(Shape) && Piece.CanLieWidthAlongPath())
	{
		Choices.ToggleOnItsSide(Shape);
	}
	if (bFlipPressed && FBuilderChoices::CanFlip(Shape) && !Choices.IsHorizontal(Shape))
	{
		Choices.ToggleFlip(Shape);
	}
	if (bWiderPressed)
	{
		Choices.ChangeWidth(1);
	}
	if (bNarrowerPressed)
	{
		Choices.ChangeWidth(-1);
	}
}
