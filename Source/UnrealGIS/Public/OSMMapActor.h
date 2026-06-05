// Copyright UnrealGIS. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OSMTypes.h"
#include "OSMMapActor.generated.h"

class UProceduralMeshComponent;

/**
 * Actor that represents an imported OSM map.
 * Contains ProceduralMeshComponents for buildings, roads, and areas.
 */
UCLASS(BlueprintType, Blueprintable)
class UNREALGIS_API AOSMMapActor : public AActor
{
	GENERATED_BODY()

public:
	AOSMMapActor();

	/** Import an OSM file and generate the 3D map. */
	UFUNCTION(BlueprintCallable, Category = "GIS")
	bool ImportOSMFile(const FString& FilePath, const FOSMImportSettings& Settings);

	/** Clear all generated geometry. */
	UFUNCTION(BlueprintCallable, Category = "GIS")
	void ClearMap();

	/** The parsed OSM data (available after import). */
	UPROPERTY(BlueprintReadOnly, Category = "GIS")
	FOSMData ParsedData;

	/** Path of the imported file. */
	UPROPERTY(BlueprintReadOnly, Category = "GIS")
	FString SourceFilePath;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GIS")
	TObjectPtr<UProceduralMeshComponent> BuildingsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GIS")
	TObjectPtr<UProceduralMeshComponent> RoadsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GIS")
	TObjectPtr<UProceduralMeshComponent> AreasMesh;

private:
	/** Create default vertex-color materials for the mesh components. */
	void SetupDefaultMaterials();
};
