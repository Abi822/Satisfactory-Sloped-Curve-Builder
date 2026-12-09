#include "KeyPanel/KeyPanel.h"

#include "Algo/Compare.h"
#include "Config/BuilderConfig.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace KeyPanelTiming
{
	constexpr double HideAfterSeconds = 0.25;
	constexpr int32 ViewportLayer = 1000;
}

FKeyPanel& FKeyPanel::Local()
{
	static FKeyPanel* Panel = new FKeyPanel();
	return *Panel;
}

void FKeyPanel::Show(const APlayerController& Controller, TConstArrayView<FKeyPanelRow> Rows)
{
	UWorld* World = Controller.GetWorld();
	if (!World)
	{
		return;
	}
	ShowingController = &Controller;
	if (AttachedWorld.Get() != World)
	{
		AttachTo(*World);
	}
	if (!Root.IsValid())
	{
		return;
	}
	ShowRows(Rows);
	LastShownSeconds = FPlatformTime::Seconds();
}

void FKeyPanel::AttachTo(UWorld& World)
{
	if (UGameViewportClient* PreviousViewport = AttachedViewport.Get(); PreviousViewport && Root.IsValid())
	{
		PreviousViewport->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	AttachedWorld = &World;
	AttachedViewport = World.GetGameViewport();
	ShownRows.Reset();
	if (!AttachedViewport.IsValid())
	{
		Root.Reset();
		RowList.Reset();
		return;
	}

	Root = SNew(SBox)
		.Visibility(TAttribute<EVisibility>::CreateRaw(this, &FKeyPanel::CurrentVisibility))
		[
			SNew(SScaleBox)
			.Stretch(EStretch::ScaleToFitY)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			[
				SNew(SBox)
				.HeightOverride_Lambda([] { return FOptionalSize(FKeyPanelStyle::ScreenHeight()); })
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Top)
				.Padding_Static(&FKeyPanelStyle::PanelPadding)
				[
					SAssignNew(RowList, SVerticalBox)
				]
			]
		];
	AttachedViewport->AddViewportWidgetContent(Root.ToSharedRef(), KeyPanelTiming::ViewportLayer);
}

void FKeyPanel::ShowRows(TConstArrayView<FKeyPanelRow> Rows)
{
	if (Algo::Compare(ShownRows, Rows))
	{
		return;
	}
	ShownRows = TArray<FKeyPanelRow>(Rows);
	RowList->ClearChildren();
	for (const FKeyPanelRow& Row : ShownRows)
	{
		RowList->AddSlot()
			.AutoHeight()
			.HAlign(HAlign_Left)
			.Padding(FKeyPanelStyle::RowSlotPadding)
			[
				MakeRow(Row)
			];
	}
}

TSharedRef<SWidget> FKeyPanel::MakeRow(const FKeyPanelRow& Row) const
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(Style.LabelBackground())
			.Padding(FKeyPanelStyle::LabelPadding)
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(Row.Label)
				.Font(Style.LabelFont())
				.ColorAndOpacity(FKeyPanelStyle::TextColor)
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(FKeyPanelStyle::KeySlotPadding)
		[
			SNew(SBorder)
			.BorderImage(Style.KeyBackground())
			.Padding(FKeyPanelStyle::KeyPadding)
			[
				SNew(STextBlock)
				.Text(Row.Keys)
				.Font(Style.KeyFont())
				.ColorAndOpacity(FKeyPanelStyle::TextColor)
			]
		];
}

bool FKeyPanel::IsMenuOpen() const
{
	const APlayerController* Controller = ShowingController.Get();
	return Controller && Controller->ShouldShowMouseCursor();
}

EVisibility FKeyPanel::CurrentVisibility() const
{
	if (!FBuilderConfig::ShowsKeyPanel() || IsMenuOpen())
	{
		return EVisibility::Collapsed;
	}
	const bool bRecentlyShown = LastShownSeconds >= 0.0 && FPlatformTime::Seconds() - LastShownSeconds < KeyPanelTiming::HideAfterSeconds;
	return bRecentlyShown ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}
