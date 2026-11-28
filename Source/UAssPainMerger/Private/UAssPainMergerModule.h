#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

DECLARE_LOG_CATEGORY_EXTERN(LogUAssPainMerger, Log, All);

namespace UAssPainMerger
{
	/** Id of the Asset Merges tab (Window > Asset Merges). */
	inline FName GetTabName() { return FName(TEXT("UAssPainMerger")); }
}

class FUAssPainMergerModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	bool bTabRegistered = false;
};
