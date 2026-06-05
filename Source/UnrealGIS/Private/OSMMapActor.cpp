// Copyright UnrealGIS. All Rights Reserved.
#include "OSMMapActor.h"
#include "OSMParser.h"
#include "OSMMeshBuilder.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AOSMMapActor::AOSMMapActor()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BuildingsMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Buildings"));
	BuildingsMesh->SetupAttachment(Root);
	BuildingsMesh->bUseComplexAsSimpleCollision = false;

	RoadsMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Roads"));
	RoadsMesh->SetupAttachment(Root);
	RoadsMesh->bUseComplexAsSimpleCollision = false;

	AreasMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Areas"));
	AreasMesh->SetupAttachment(Root);
	AreasMesh->bUseComplexAsSimpleCollision = false;
}

bool AOSMMapActor::ImportOSMFile(const FString& FilePath, const FOSMImportSettings& Settings)
{
	ClearMap();
	SourceFilePath = FilePath;

	// 1. Parse
	if (!FOSMParser::ParseFile(FilePath, ParsedData))
	{
		UE_LOG(LogTemp, Error, TEXT("UnrealGIS: Failed to parse OSM file: %s"), *FilePath);
		return false;
	}

	if (ParsedData.Nodes.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("UnrealGIS: OSM file contains no nodes."));
		return false;
	}

	// 2. Build mesh
	FOSMMeshBuilder Builder(ParsedData, Settings);
	Builder.Build();

	// 3. Apply to components
	Builder.ApplyToComponent(BuildingsMesh, RoadsMesh, AreasMesh);

	// 4. Setup materials
	SetupDefaultMaterials();

	UE_LOG(LogTemp, Log, TEXT("UnrealGIS: Import complete. %d nodes, %d ways."),
		ParsedData.Nodes.Num(), ParsedData.Ways.Num());
	return true;
}

void AOSMMapActor::ClearMap()
{
	if (BuildingsMesh) BuildingsMesh->ClearAllMeshSections();
	if (RoadsMesh) RoadsMesh->ClearAllMeshSections();
	if (AreasMesh) AreasMesh->ClearAllMeshSections();
	ParsedData = FOSMData();
	SourceFilePath.Empty();
}

void AOSMMapActor::SetupDefaultMaterials()
{
	// Use the default material with vertex colors enabled.
	// In a production plugin you'd create proper materials with node graphs.
	auto MakeVertexColorMat = [](const FLinearColor& BaseColor) -> UMaterialInstanceDynamic*
	{
		UMaterial* BaseMat = UMaterial::GetDefaultMaterial(MD_Surface);
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, nullptr);
		// Default material doesn't have a "BaseColor" param but the vertex colors
		// from ProceduralMesh will display in unlit/debug modes.
		// For lit mode, the user should assign a proper material.
		return MID;
	};

	// We set the mesh components to use vertex colors by default.
	// The ProceduralMeshComponent already supports vertex colors in its default material.
	// No explicit material override needed for vertex-color display in editor.
}
