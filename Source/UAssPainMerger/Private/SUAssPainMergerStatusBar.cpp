#include "SUAssPainMergerStatusBar.h"

#include "Editor.h"
#include "UAssPainMergerSubsystem.h"
#include "Misc/PackageName.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "ToolMenus.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UAssPainMerger"

namespace
{
	/** The tooltip lists this many merges, then "and N more". */
	constexpr int32 MaxTooltipMerges = 10;

	const UUAssPainMergerSubsystem* GetMergeSubsystem()
	{
		return GEditor ? GEditor->GetEditorSubsystem<UUAssPainMergerSubsystem>() : nullptr;
	}
}

void SUAssPainMergerStatusBar::Construct(const FArguments& InArgs)
{
	// Looks like the other entries of the status bar.
	ChildSlot
	[
		SNew(SButton)
		.ContentPadding(FMargin(6.0f, 0.0f))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.Visibility(this, &SUAssPainMergerStatusBar::GetEntryVisibility)
		.ToolTipText(this, &SUAssPainMergerStatusBar::GetTooltip)
		.OnClicked_Lambda([]()
		{
			UUAssPainMergerSubsystem::OpenMergeTab();
			return FReply::Handled();
		})
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("SourceControl.Integrate"))
				.ColorAndOpacity(this, &SUAssPainMergerStatusBar::GetColor)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(5.0f, 0.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText"))
				.Text(this, &SUAssPainMergerStatusBar::GetText)
				.ColorAndOpacity(this, &SUAssPainMergerStatusBar::GetColor)
			]
		]
	];
}

void SUAssPainMergerStatusBar::Register(void* Owner)
{
	FToolMenuOwnerScoped OwnerScoped(Owner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.StatusBar.ToolBar");
	if (!Menu)
	{
		return;
	}
	FToolMenuSection& Section = Menu->FindOrAddSection("SourceControl");
	FToolMenuEntry Entry = FToolMenuEntry::InitWidget("AssetMergeStatusBar", SNew(SUAssPainMergerStatusBar), FText::GetEmpty(), true, false);
	Section.AddEntry(Entry);
}

EVisibility SUAssPainMergerStatusBar::GetEntryVisibility() const
{
	const UUAssPainMergerSubsystem* Subsystem = GetMergeSubsystem();
	return Subsystem && Subsystem->GetEntries().Num() > 0 ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SUAssPainMergerStatusBar::GetText() const
{
	const UUAssPainMergerSubsystem* Subsystem = GetMergeSubsystem();
	const int32 Num = Subsystem ? Subsystem->GetToApplyNum() : 0;
	return Num == 0
		? LOCTEXT("MergeStatusDone", "Merges Done")
		: FText::Format(LOCTEXT("MergeStatusToApply", "{0} Merge(s) to Apply"), FText::AsNumber(Num));
}

FText SUAssPainMergerStatusBar::GetTooltip() const
{
	const UUAssPainMergerSubsystem* Subsystem = GetMergeSubsystem();
	if (!Subsystem)
	{
		return FText::GetEmpty();
	}
	const TArray<UUAssPainMergerSubsystem::FEntry>& Entries = Subsystem->GetEntries();
	FString List;
	for (int32 Index = 0; Index < FMath::Min(Entries.Num(), MaxTooltipMerges); ++Index)
	{
		List += FString::Printf(TEXT("\n  %s: %s"), *FPackageName::GetShortName(Entries[Index].File.Location.PackageName),
			UAssPainMerger::LexToString(Subsystem->GetStatus(Entries[Index])));
	}
	if (Entries.Num() > MaxTooltipMerges)
	{
		List += FText::Format(LOCTEXT("MergeTooltipMore", "\n  and {0} more"), FText::AsNumber(Entries.Num() - MaxTooltipMerges)).ToString();
	}
	return FText::Format(LOCTEXT("MergeTooltip", "Asset merges saved by the merge tool:{0}\nDelete a merge in the tab once it is done. Click to open the Asset Merges tab."),
		FText::FromString(List));
}

FSlateColor SUAssPainMergerStatusBar::GetColor() const
{
	const UUAssPainMergerSubsystem* Subsystem = GetMergeSubsystem();
	return Subsystem && Subsystem->GetToApplyNum() > 0 ? FStyleColors::Warning : FSlateColor::UseForeground();
}

#undef LOCTEXT_NAMESPACE
