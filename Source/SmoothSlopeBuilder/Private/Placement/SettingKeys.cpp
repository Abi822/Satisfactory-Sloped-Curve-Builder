#include "Placement/SettingKeys.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "Placement/BuilderSettings.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

const FKey FSettingKeys::ShapeKey = EKeys::LeftAlt;
const FKey FSettingKeys::WiderKey = EKeys::PageUp;
const FKey FSettingKeys::NarrowerKey = EKeys::PageDown;
const FKey FSettingKeys::BendKey = EKeys::CapsLock;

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
	return Controller.IsInputKeyDown(BendKey) || IsCapsLockHeldOnKeyboard();
}

bool FSettingKeys::IsCapsLockHeldOnKeyboard()
{
#if PLATFORM_WINDOWS
	return BendKey == EKeys::CapsLock && (::GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0;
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

bool FSettingKeys::FPressDetector::WasPressed(const APlayerController& Controller)
{
	const bool bIsDown = Controller.IsInputKeyDown(Key);
	const bool bPressed = bIsDown && !bWasDown;
	bWasDown = bIsDown;
	return bPressed;
}

void FSettingKeys::Poll(const APlayerController& Controller, bool bHologramIsLocked, FBuilderSettings& Settings)
{
	if (LastPolledFrame == GFrameCounter)
	{
		return;
	}
	const bool bMissedFrames = LastPolledFrame + 1 < GFrameCounter;
	LastPolledFrame = GFrameCounter;

	if (FBuilderSettings::UsesBendSize(Settings.GetShape()) && IsBendKeyHeld(Controller))
	{
		Settings.ChangeBendSize(WheelStepsThisFrame(Controller));
	}

	const bool bShapePressed = ShapePress.WasPressed(Controller);
	const bool bWiderPressed = WiderPress.WasPressed(Controller);
	const bool bNarrowerPressed = NarrowerPress.WasPressed(Controller);
	if (bMissedFrames || bHologramIsLocked)
	{
		return;
	}
	if (bShapePressed)
	{
		Settings.NextShape();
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
