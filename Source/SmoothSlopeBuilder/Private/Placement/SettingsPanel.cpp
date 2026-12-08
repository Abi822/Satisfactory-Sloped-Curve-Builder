#include "Placement/SettingsPanel.h"

#include "Algo/Compare.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace SettingsPanelTiming
{
	constexpr double HideAfterSeconds = 0.25;
	constexpr int32 ViewportLayer = 5;
}

FSettingsPanel& FSettingsPanel::Local()
{
	static FSettingsPanel* Panel = new FSettingsPanel();
	return *Panel;
}

void FSettingsPanel::Show(UWorld& World, TConstArrayView<FSettingRow> Rows)
{
	if (AttachedWorld.Get() != &World)
	{
		AttachTo(World);
	}
	if (!Root.IsValid())
	{
		return;
	}
	ShowRows(Rows);
	LastShownSeconds = FPlatformTime::Seconds();
}

void FSettingsPanel::AttachTo(UWorld& World)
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
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FSettingsPanelStyle::PanelPadding)
		.Visibility(TAttribute<EVisibility>::CreateRaw(this, &FSettingsPanel::CurrentVisibility))
		[
			SAssignNew(RowList, SVerticalBox)
		];
	AttachedViewport->AddViewportWidgetContent(Root.ToSharedRef(), SettingsPanelTiming::ViewportLayer);
}

void FSettingsPanel::ShowRows(TConstArrayView<FSettingRow> Rows)
{
	if (Algo::Compare(ShownRows, Rows))
	{
		return;
	}
	ShownRows = TArray<FSettingRow>(Rows);
	RowList->ClearChildren();
	for (const FSettingRow& Row : ShownRows)
	{
		RowList->AddSlot()
			.AutoHeight()
			.Padding(FSettingsPanelStyle::RowSlotPadding)
			[
				MakeRow(Row)
			];
	}
}

TSharedRef<SWidget> FSettingsPanel::MakeRow(const FSettingRow& Row) const
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(Style.LabelBackground())
			.Padding(FSettingsPanelStyle::LabelPadding)
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(Row.Label)
				.Font(Style.LabelFont())
				.ColorAndOpacity(FSettingsPanelStyle::TextColor)
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(FSettingsPanelStyle::KeySlotPadding)
		[
			SNew(SBorder)
			.BorderImage(Style.KeyBackground())
			.Padding(FSettingsPanelStyle::KeyPadding)
			[
				SNew(STextBlock)
				.Text(Row.Keys)
				.Font(Style.KeyFont())
				.ColorAndOpacity(FSettingsPanelStyle::TextColor)
			]
		];
}

EVisibility FSettingsPanel::CurrentVisibility() const
{
	const bool bRecentlyShown = LastShownSeconds >= 0.0 && FPlatformTime::Seconds() - LastShownSeconds < SettingsPanelTiming::HideAfterSeconds;
	return bRecentlyShown ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}
