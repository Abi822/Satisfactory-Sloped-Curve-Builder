#include "Placement/SettingsPanelStyle.h"

#include "Config/BuilderConfig.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace SettingsPanelLook
{
	const TCHAR* const GameFontPath = TEXT("/Game/FactoryGame/Interface/Font/DescriptionText.DescriptionText");
	const FName LabelTypeface(TEXT("SemiBold"));
	const FName KeyTypeface(TEXT("SemiBold"));
	constexpr float LabelSize = 12.0f;
	constexpr float KeySize = 11.0f;
	const FLinearColor LabelBackground(0.0f, 0.0f, 0.0f, 0.5f);
	const FColor KeyBackgroundSRGB(77, 192, 221);
}

const float FSettingsPanelStyle::UnscaledScreenHeight = 1080.0f;
const float FSettingsPanelStyle::PanelLeft = 10.0f;
const FLinearColor FSettingsPanelStyle::TextColor(1.0f, 1.0f, 1.0f, 1.0f);
const FMargin FSettingsPanelStyle::LabelPadding(10.0f, 7.5f);
const FMargin FSettingsPanelStyle::KeyPadding(8.5f, 0.0f);
const FMargin FSettingsPanelStyle::KeySlotPadding(10.0f, -4.5f, 10.0f, 0.0f);
const FMargin FSettingsPanelStyle::RowSlotPadding(0.0f, 0.0f, 0.0f, 11.0f);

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

float FSettingsPanelStyle::ScreenHeight()
{
	return UnscaledScreenHeight / FBuilderConfig::KeyPanelSize();
}

FMargin FSettingsPanelStyle::PanelPadding()
{
	const float Size = FBuilderConfig::KeyPanelSize();
	return FMargin(PanelLeft / Size, FBuilderConfig::KeyPanelTop() / Size, 0.0f, 0.0f);
}
