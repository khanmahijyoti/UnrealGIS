// Copyright UnrealGIS. All Rights Reserved.
#include "UnrealGISModule.h"

#define LOCTEXT_NAMESPACE "FUnrealGISModule"

void FUnrealGISModule::StartupModule()
{
	UE_LOG(LogTemp, Log, TEXT("UnrealGIS: Runtime module loaded."));
}

void FUnrealGISModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealGISModule, UnrealGIS)
