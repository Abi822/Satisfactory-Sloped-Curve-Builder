#pragma once

#include "CoreMinimal.h"
#include "Layout/Visibility.h"
#include "Placement/SettingRow.h"
#include "Placement/SettingsPanelStyle.h"

class SVerticalBox;
class SWidget;
class UGameViewportClient;
class UWorld;

class FSettingsPanel
{
public:
	static FSettingsPanel& Local();

	void Show(UWorld& World, TConstArrayView<FSettingRow> Rows);

private:
	FSettingsPanel() = default;

	void AttachTo(UWorld& World);
	void ShowRows(TConstArrayView<FSettingRow> Rows);
	TSharedRef<SWidget> MakeRow(const FSettingRow& Row) const;
	EVisibility CurrentVisibility() const;

	FSettingsPanelStyle Style;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SVerticalBox> RowList;
	TWeakObjectPtr<UWorld> AttachedWorld;
	TWeakObjectPtr<UGameViewportClient> AttachedViewport;
	TArray<FSettingRow> ShownRows;
	double LastShownSeconds = -1.0;
};
