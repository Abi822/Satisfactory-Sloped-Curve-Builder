#include "Placement/SettingsPanelStyle.h"

#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace SettingsPanelLook
{
	const TCHAR* const GameFontPath = TEXT("/Game/FactoryGame/Interface/Font/DescriptionText.DescriptionText");
	const FName LabelTypeface(TEXT("Regular"));
	const FName KeyTypeface(TEXT("SemiBold"));
	constexpr float LabelSize = 10.0f;
	constexpr float KeySize = 8.0f;
	const FLinearColor LabelBackground(0.0f, 0.0f, 0.0f, 0.5f);
	const FColor KeyBackgroundSRGB(77, 192, 221);
}

const FLinearColor FSettingsPanelStyle::TextColor(1.0f, 1.0f, 1.0f, 1.0f);
const FMargin FSettingsPanelStyle::PanelPadding(8.0f, 567.0f, 0.0f, 0.0f);
const FMargin FSettingsPanelStyle::LabelPadding(8.0f, 5.0f);
const FMargin FSettingsPanelStyle::KeyPadding(7.0f, 0.0f);
const FMargin FSettingsPanelStyle::KeySlotPadding(7.5f, -2.5f, 7.5f, 0.0f);
const FMargin FSettingsPanelStyle::RowSlotPadding(0.0f, 0.0f, 0.0f, 10.0f);

FSettingsPanelStyle::FSettingsPanelStyle()
	: LabelBrush(SettingsPanelLook::LabelBackground)
	, KeyBrush(FLinearColor::FromSRGBColor(SettingsPanelLook::KeyBackgroundSRGB))
	, GameFontObject(LoadObject<UFont>(nullptr, SettingsPanelLook::GameFontPath))
{
}

FSlateFontInfo FSettingsPanelStyle::LabelFont() const
{
	return GameFont(SettingsPanelLook::LabelTypeface, SettingsPanelLook::LabelSize);
}

FSlateFontInfo FSettingsPanelStyle::KeyFont() const
{
	return GameFont(SettingsPanelLook::KeyTypeface, SettingsPanelLook::KeySize);
}

FSlateFontInfo FSettingsPanelStyle::GameFont(FName Typeface, float Size) const
{
	if (GameFontObject.IsValid())
	{
		return FSlateFontInfo(GameFontObject.Get(), Size, Typeface);
	}
	return FCoreStyle::GetDefaultFontStyle(Typeface, Size);
}
