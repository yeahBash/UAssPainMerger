#include "SUAssPainMergeStatusBar.h"

#include "Editor.h"
#include "UAssPainMergeSubsystem.h"
#include "Misc/PackageName.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "ToolMenus.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UAssPainMerge"

namespace
{
	/** The tooltip lists this many merges, then "and N more". */
	constexpr int32 MaxTooltipMerges = 10;

	const UUAssPainMergeSubsystem* GetMergeSubsystem()
	{
		return GEditor ? GEditor->GetEditorSubsystem<UUAssPainMergeSubsystem>() : nullptr;
	}
}

void SUAssPainMergeStatusBar::Construct(const FArguments& InArgs)
{
	// Looks like the other entries of the status bar.
	ChildSlot
	[
		SNew(SButton)
		.ContentPadding(FMargin(6.0f, 0.0f))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.Visibility(this, &SUAssPainMergeStatusBar::GetEntryVisibility)
		.ToolTipText(this, &SUAssPainMergeStatusBar::GetTooltip)
		.OnClicked_Lambda([]()
		{
			UUAssPainMergeSubsystem::OpenMergeTab();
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
				.ColorAndOpacity(this, &SUAssPainMergeStatusBar::GetColor)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(5.0f, 0.0f, 0.0f, 0.0f))
			[
				SNew(STextBlock)
				.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText"))
				.Text(this, &SUAssPainMergeStatusBar::GetText)
				.ColorAndOpacity(this, &SUAssPainMergeStatusBar::GetColor)
			]
		]
	];
}

void SUAssPainMergeStatusBar::Register(void* Owner)
{
	FToolMenuOwnerScoped OwnerScoped(Owner);
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.StatusBar.ToolBar");
	if (!Menu)
	{
		return;
	}
	FToolMenuSection& Section = Menu->FindOrAddSection("SourceControl");
	FToolMenuEntry Entry = FToolMenuEntry::InitWidget("AssetMergeStatusBar", SNew(SUAssPainMergeStatusBar), FText::GetEmpty(), true, false);
	Section.AddEntry(Entry);
}

EVisibility SUAssPainMergeStatusBar::GetEntryVisibility() const
{
	const UUAssPainMergeSubsystem* Subsystem = GetMergeSubsystem();
	return Subsystem && Subsystem->GetEntries().Num() > 0 ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SUAssPainMergeStatusBar::GetText() const
{
	const UUAssPainMergeSubsystem* Subsystem = GetMergeSubsystem();
	const int32 Num = Subsystem ? Subsystem->GetToApplyNum() : 0;
	return Num == 0
		? LOCTEXT("MergeStatusDone", "Merges Done")
		: FText::Format(LOCTEXT("MergeStatusToApply", "{0} Merge(s) to Apply"), FText::AsNumber(Num));
}

FText SUAssPainMergeStatusBar::GetTooltip() const
{
	const UUAssPainMergeSubsystem* Subsystem = GetMergeSubsystem();
	if (!Subsystem)
	{
		return FText::GetEmpty();
	}
	const TArray<UUAssPainMergeSubsystem::FEntry>& Entries = Subsystem->GetEntries();
	FString List;
	for (int32 Index = 0; Index < FMath::Min(Entries.Num(), MaxTooltipMerges); ++Index)
	{
		List += FString::Printf(TEXT("\n  %s: %s"), *FPackageName::GetShortName(Entries[Index].File.Location.PackageName),
			UAssPainMerge::LexToString(Subsystem->GetStatus(Entries[Index])));
	}
	if (Entries.Num() > MaxTooltipMerges)
	{
		List += FText::Format(LOCTEXT("MergeTooltipMore", "\n  and {0} more"), FText::AsNumber(Entries.Num() - MaxTooltipMerges)).ToString();
	}
	return FText::Format(LOCTEXT("MergeTooltip", "Asset merges saved by the merge tool:{0}\nDelete a merge in the tab once it is done. Click to open the Asset Merges tab."),
		FText::FromString(List));
}

FSlateColor SUAssPainMergeStatusBar::GetColor() const
{
	const UUAssPainMergeSubsystem* Subsystem = GetMergeSubsystem();
	return Subsystem && Subsystem->GetToApplyNum() > 0 ? FStyleColors::Warning : FSlateColor::UseForeground();
}

#undef LOCTEXT_NAMESPACE
