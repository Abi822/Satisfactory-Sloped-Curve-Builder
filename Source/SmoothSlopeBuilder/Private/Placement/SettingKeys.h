#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AFGHologram;
class APlayerController;
class FBuilderSettings;

class FSettingKeys
{
public:
	static const FKey ShapeKey;
	static const FKey WiderKey;
	static const FKey NarrowerKey;
	static const FKey BendKey;

	static FSettingKeys& Local();
	static APlayerController* LocalControllerOf(const AFGHologram& Hologram);
	static bool IsBendKeyHeld(const APlayerController& Controller);

	void Poll(const APlayerController& Controller, bool bHologramIsLocked, FBuilderSettings& Settings);

private:
	static bool IsCapsLockHeldOnKeyboard();
	static int32 WheelStepsThisFrame(const APlayerController& Controller);

	class FPressDetector
	{
	public:
		explicit FPressDetector(const FKey& InKey) : Key(InKey) {}
		bool WasPressed(const APlayerController& Controller);

	private:
		FKey Key;
		bool bWasDown = true;
	};

	FPressDetector ShapePress{ShapeKey};
	FPressDetector WiderPress{WiderKey};
	FPressDetector NarrowerPress{NarrowerKey};
	uint64 LastPolledFrame = 0;
};
