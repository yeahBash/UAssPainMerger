#include "UAssPainMergerModule.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Modules/ModuleManager.h"
#include "SUAssPainMergerPanel.h"
#include "SUAssPainMergerStatusBar.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

DEFINE_LOG_CATEGORY(LogUAssPainMerger);

#define LOCTEXT_NAMESPACE "UAssPainMerger"

void FUAssPainMergerModule::StartupModule()
{
	if (IsRunningCommandlet() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(UAssPainMerger::GetTabName(), FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
		{
			return SNew(SDockTab)
				.TabRole(ETabRole::NomadTab)
				[
					SNew(SUAssPainMergerPanel)
				];
		}))
		.SetDisplayName(LOCTEXT("MergeTabTitle", "Asset Merges"))
		.SetTooltipText(LOCTEXT("MergeTabTooltip", "Asset merges saved by the merge tool: apply the merged values to the assets."))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "SourceControl.Integrate"));
	bTabRegistered = true;

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateLambda([this]()
	{
		SUAssPainMergerStatusBar::Register(this);
	}));
}

void FUAssPainMergerModule::ShutdownModule()
{
	if (bTabRegistered && UObjectInitialized() && UToolMenus::TryGet())
	{
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
	}
	if (bTabRegistered && FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UAssPainMerger::GetTabName());
	}
	bTabRegistered = false;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUAssPainMergerModule, UAssPainMerger);
