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

	static const FLinearColor TextColor;
	static const FMargin PanelPadding;
	static const FMargin LabelPadding;
	static const FMargin KeyPadding;
	static const FMargin KeySlotPadding;
	static const FMargin RowSlotPadding;

private:
	FSlateFontInfo GameFont(FName Typeface, float Size) const;

	FSlateColorBrush LabelBrush;
	FSlateColorBrush KeyBrush;
	TStrongObjectPtr<UFont> GameFontObject;
};
