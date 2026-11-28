#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * The asset merges entry in the editor's status bar, in its source control section: how many merges are left to apply, or that they are
 * done and wait to be deleted. Hidden while there is no merge file. The tooltip lists them; clicking opens the Asset Merges tab.
 */
class SUAssPainMergerStatusBar : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUAssPainMergerStatusBar) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Adds the widget to the level editor's status bar. */
	static void Register(void* Owner);

private:
	EVisibility GetEntryVisibility() const;
	FText GetText() const;
	FText GetTooltip() const;
	FSlateColor GetColor() const;
};
