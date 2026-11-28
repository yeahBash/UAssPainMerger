#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

DECLARE_LOG_CATEGORY_EXTERN(LogUAssPainMerge, Log, All);

namespace UAssPainMerge
{
	/** Id of the Asset Merges tab (Window > Asset Merges). */
	inline FName GetTabName() { return FName(TEXT("UAssPainMerge")); }
}

class FUAssPainMergeModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	bool bTabRegistered = false;
};
