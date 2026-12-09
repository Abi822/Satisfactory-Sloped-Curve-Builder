#include "KeyPanel/KeyPanelStyle.h"

#include "Config/BuilderConfig.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace KeyPanelLook
{
	const TCHAR* const GameFontPath = TEXT("/Game/FactoryGame/Interface/Font/DescriptionText.DescriptionText");
	const FName LabelTypeface(TEXT("SemiBold"));
	const FName KeyTypeface(TEXT("SemiBold"));
	constexpr float LabelSize = 12.0f;
	constexpr float KeySize = 11.0f;
	const FLinearColor LabelBackground(0.0f, 0.0f, 0.0f, 0.5f);
	const FColor KeyBackgroundSRGB(77, 192, 221);
}

const float FKeyPanelStyle::UnscaledScreenHeight = 1080.0f;
const float FKeyPanelStyle::PanelLeft = 10.0f;
const FLinearColor FKeyPanelStyle::TextColor(1.0f, 1.0f, 1.0f, 1.0f);
const FMargin FKeyPanelStyle::LabelPadding(10.0f, 7.5f);
const FMargin FKeyPanelStyle::KeyPadding(8.5f, 0.0f);
const FMargin FKeyPanelStyle::KeySlotPadding(10.0f, -4.5f, 10.0f, 0.0f);
const FMargin FKeyPanelStyle::RowSlotPadding(0.0f, 0.0f, 0.0f, 11.0f);

FKeyPanelStyle::FKeyPanelStyle()
	: LabelBrush(KeyPanelLook::LabelBackground)
	, KeyBrush(FLinearColor::FromSRGBColor(KeyPanelLook::KeyBackgroundSRGB))
	, GameFontObject(LoadObject<UFont>(nullptr, KeyPanelLook::GameFontPath))
{
}

FSlateFontInfo FKeyPanelStyle::LabelFont() const
{
	return GameFont(KeyPanelLook::LabelTypeface, KeyPanelLook::LabelSize);
}

FSlateFontInfo FKeyPanelStyle::KeyFont() const
{
	return GameFont(KeyPanelLook::KeyTypeface, KeyPanelLook::KeySize);
}

FSlateFontInfo FKeyPanelStyle::GameFont(FName Typeface, float Size) const
{
	if (GameFontObject.IsValid())
	{
		return FSlateFontInfo(GameFontObject.Get(), Size, Typeface);
	}
	return FCoreStyle::GetDefaultFontStyle(Typeface, Size);
}

float FKeyPanelStyle::ScreenHeight()
{
	return UnscaledScreenHeight / FBuilderConfig::KeyPanelSize();
}

FMargin FKeyPanelStyle::PanelPadding()
{
	const float Size = FBuilderConfig::KeyPanelSize();
	return FMargin(PanelLeft / Size, FBuilderConfig::KeyPanelTop() / Size, 0.0f, 0.0f);
}
