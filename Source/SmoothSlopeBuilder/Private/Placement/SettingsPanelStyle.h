#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "UObject/StrongObjectPtr.h"

class UFont;

class FSettingsPanelStyle
{
public:
	FSettingsPanelStyle();

	FSlateFontInfo LabelFont() const;
	FSlateFontInfo KeyFont() const;

	const FSlateBrush* LabelBackground() const { return &LabelBrush; }
	const FSlateBrush* KeyBackground() const { return &KeyBrush; }

	static float ScreenHeight();
	static FMargin PanelPadding();

	static const FLinearColor TextColor;
	static const FMargin LabelPadding;
	static const FMargin KeyPadding;
	static const FMargin KeySlotPadding;
	static const FMargin RowSlotPadding;

private:
	FSlateFontInfo GameFont(FName Typeface, float Size) const;

	static const float UnscaledScreenHeight;
	static const float PanelLeft;

	FSlateColorBrush LabelBrush;
	FSlateColorBrush KeyBrush;
	TStrongObjectPtr<UFont> GameFontObject;
};
