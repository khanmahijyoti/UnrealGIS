// Copyright UnrealGIS. All Rights Reserved.
#pragma once

#include "Modules/ModuleManager.h"

class FUnrealGISEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	void OnImportOSM();
	TSharedPtr<class FUICommandList> PluginCommands;
};
