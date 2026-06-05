// Copyright UnrealGIS. All Rights Reserved.
// Data structures for parsed OpenStreetMap elements.
#pragma once

#include "CoreMinimal.h"
#include "OSMTypes.generated.h"

/** A single OSM node (geographic point). */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMNode
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int64 Id = 0;
	UPROPERTY(BlueprintReadOnly) double Latitude = 0.0;
	UPROPERTY(BlueprintReadOnly) double Longitude = 0.0;
	UPROPERTY(BlueprintReadOnly) TMap<FString, FString> Tags;
};

/** A single OSM way (ordered list of node references). */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMWay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int64 Id = 0;
	UPROPERTY(BlueprintReadOnly) TArray<int64> NodeIds;
	UPROPERTY(BlueprintReadOnly) TMap<FString, FString> Tags;

	/** Whether the first and last nodes are the same (closed polygon). */
	bool IsClosed() const
	{
		return NodeIds.Num() >= 3 && NodeIds[0] == NodeIds.Last();
	}

	/** Check if any tag key matches one of the given keys. */
	bool HasAnyTag(const TArray<FString>& Keys) const
	{
		for (const auto& Key : Keys)
		{
			if (Tags.Contains(Key)) return true;
		}
		return false;
	}
};

/** A member of an OSM relation. */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMRelationMember
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Type; // "node", "way", "relation"
	UPROPERTY(BlueprintReadOnly) int64 Ref = 0;
	UPROPERTY(BlueprintReadOnly) FString Role;
};

/** An OSM relation. */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMRelation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int64 Id = 0;
	UPROPERTY(BlueprintReadOnly) TArray<FOSMRelationMember> Members;
	UPROPERTY(BlueprintReadOnly) TMap<FString, FString> Tags;
};

/** Geographic bounding box. */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMBounds
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) double MinLat = 0.0;
	UPROPERTY(BlueprintReadOnly) double MinLon = 0.0;
	UPROPERTY(BlueprintReadOnly) double MaxLat = 0.0;
	UPROPERTY(BlueprintReadOnly) double MaxLon = 0.0;

	bool IsValid() const { return MaxLat > MinLat && MaxLon > MinLon; }

	double CenterLat() const { return (MinLat + MaxLat) * 0.5; }
	double CenterLon() const { return (MinLon + MaxLon) * 0.5; }
};

/** Complete parsed result of an OSM XML file. */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FOSMBounds Bounds;
	UPROPERTY(BlueprintReadOnly) TMap<int64, FOSMNode> Nodes;
	UPROPERTY(BlueprintReadOnly) TArray<FOSMWay> Ways;
	UPROPERTY(BlueprintReadOnly) TArray<FOSMRelation> Relations;
};

/** Import settings exposed to the user. */
USTRUCT(BlueprintType)
struct UNREALGIS_API FOSMImportSettings
{
	GENERATED_BODY()

	/** Import buildings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bImportBuildings = true;

	/** Import roads/highways. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bImportRoads = true;

	/** Import natural areas, parks, water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bImportAreas = true;

	/** Extrude buildings to 3D. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bExtrudeBuildings = true;

	/** Default building height (cm) when no height tag is present. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="100", UIMin="100"))
	float DefaultBuildingHeight = 1200.0f;

	/** Height per building level (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="100", UIMin="100"))
	float LevelHeight = 300.0f;

	/** Random height variation (+/- cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", UIMin="0"))
	float RandomHeightVariation = 400.0f;

	/** Road strip width (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="50", UIMin="50"))
	float RoadWidth = 600.0f;

	/** World scale multiplier (1.0 = real-world centimetre scale). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.01", UIMin="0.01"))
	float WorldScale = 100.0f;
};
