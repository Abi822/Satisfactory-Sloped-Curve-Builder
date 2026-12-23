#pragma once

#include "CoreMinimal.h"
#include "KeyPanel/KeyPanelRow.h"
#include "KeyPanel/KeyPanelStyle.h"
#include "Layout/Visibility.h"

class APlayerController;
class SVerticalBox;
class SWidget;
class UGameViewportClient;
class UWorld;

class FKeyPanel
{
public:
	static FKeyPanel &Local();

	void Show(const APlayerController &Controller, TConstArrayView<FKeyPanelRow> Rows);

private:
	FKeyPanel() = default;

	void AttachTo(UWorld &World);
	void ShowRows(TConstArrayView<FKeyPanelRow> Rows);
	TSharedRef<SWidget> MakeRow(const FKeyPanelRow &Row) const;
	static TSharedRef<SWidget> MakeTextBox(const FText &Text, const FSlateFontInfo &Font, const FSlateBrush &Background, const FMargin &Padding);
	bool IsMenuOpen() const;
	EVisibility CurrentVisibility() const;

	FKeyPanelStyle Style;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SVerticalBox> RowList;
	TWeakObjectPtr<UWorld> AttachedWorld;
	TWeakObjectPtr<UGameViewportClient> AttachedViewport;
	TWeakObjectPtr<const APlayerController> ShowingController;
	TArray<FKeyPanelRow> ShownRows;
	double LastShownSeconds = -1.0;
};
