#include "UAssPainMergeModule.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Modules/ModuleManager.h"
#include "SUAssPainMergePanel.h"
#include "SUAssPainMergeStatusBar.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

DEFINE_LOG_CATEGORY(LogUAssPainMerge);

#define LOCTEXT_NAMESPACE "UAssPainMerge"

void FUAssPainMergeModule::StartupModule()
{
	if (IsRunningCommandlet() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(UAssPainMerge::GetTabName(), FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
		{
			return SNew(SDockTab)
				.TabRole(ETabRole::NomadTab)
				[
					SNew(SUAssPainMergePanel)
				];
		}))
		.SetDisplayName(LOCTEXT("MergeTabTitle", "Asset Merges"))
		.SetTooltipText(LOCTEXT("MergeTabTooltip", "Asset merges saved by the merge tool: apply the merged values to the assets."))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "SourceControl.Integrate"));
	bTabRegistered = true;

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateLambda([this]()
	{
		SUAssPainMergeStatusBar::Register(this);
	}));
}

void FUAssPainMergeModule::ShutdownModule()
{
	if (bTabRegistered && UObjectInitialized() && UToolMenus::TryGet())
	{
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
	}
	if (bTabRegistered && FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UAssPainMerge::GetTabName());
	}
	bTabRegistered = false;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUAssPainMergeModule, UAssPainMerge);
