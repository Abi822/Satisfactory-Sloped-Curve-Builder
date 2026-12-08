#include "Placement/SettingKeys.h"

#include "Config/BuilderConfig.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "Placement/BuilderSettings.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

FSettingKeys& FSettingKeys::Local()
{
	static FSettingKeys Keys;
	return Keys;
}

APlayerController* FSettingKeys::LocalControllerOf(const AFGHologram& Hologram)
{
	const APawn* Builder = Hologram.GetConstructionInstigator();
	APlayerController* Controller = Builder ? Cast<APlayerController>(Builder->GetController()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

bool FSettingKeys::IsBendKeyHeld(const APlayerController& Controller)
{
	return Controller.IsInputKeyDown(FBuilderConfig::BendKey()) || IsCapsLockHeldOnKeyboard();
}

bool FSettingKeys::IsCapsLockHeldOnKeyboard()
{
#if PLATFORM_WINDOWS
	return FBuilderConfig::BendKey() == EKeys::CapsLock && (::GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0;
#else
	return false;
#endif
}

int32 FSettingKeys::WheelStepsThisFrame(const APlayerController& Controller)
{
	const int32 StepsUp = Controller.WasInputKeyJustPressed(EKeys::MouseScrollUp) ? 1 : 0;
	const int32 StepsDown = Controller.WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : 0;
	return StepsUp - StepsDown;
}

bool FSettingKeys::FPressDetector::WasPressed(const APlayerController& Controller, const FKey& Key)
{
	const bool bIsDown = Controller.IsInputKeyDown(Key);
	const bool bPressed = bIsDown && !bWasDown;
	bWasDown = bIsDown;
	return bPressed;
}

void FSettingKeys::Poll(const APlayerController& Controller, bool bHologramIsLocked, const FBuildPiece& Piece, FBuilderSettings& Settings)
{
	if (LastPolledFrame == GFrameCounter)
	{
		return;
	}
	const bool bMissedFrames = LastPolledFrame + 1 < GFrameCounter;
	LastPolledFrame = GFrameCounter;

	if (FBuilderSettings::UsesBendSize(Settings.ShapeFor(Piece)) && IsBendKeyHeld(Controller))
	{
		Settings.ChangeBendSize(WheelStepsThisFrame(Controller));
	}

	const bool bShapePressed = ShapePress.WasPressed(Controller, FBuilderConfig::ShapeKey());
	const bool bWiderPressed = WiderPress.WasPressed(Controller, FBuilderConfig::WiderKey());
	const bool bNarrowerPressed = NarrowerPress.WasPressed(Controller, FBuilderConfig::NarrowerKey());
	const bool bPlacementPressed = PlacementPress.WasPressed(Controller, FBuilderConfig::PlacementKey());
	const bool bFlipPressed = FlipPress.WasPressed(Controller, FBuilderConfig::FlipKey());
	if (bMissedFrames || bHologramIsLocked)
	{
		return;
	}
	if (bShapePressed)
	{
		Settings.NextShape(Piece);
	}
	const EBuildKind Shape = Settings.ShapeFor(Piece);
	if (bPlacementPressed && FBuilderSettings::UsesPlacement(Shape))
	{
		Settings.TogglePlacement(Shape);
	}
	if (bFlipPressed && FBuilderSettings::UsesFlip(Shape) && !Settings.IsHorizontal(Shape))
	{
		Settings.ToggleFlip(Shape);
	}
	if (bWiderPressed)
	{
		Settings.ChangeWidth(1);
	}
	if (bNarrowerPressed)
	{
		Settings.ChangeWidth(-1);
	}
}
