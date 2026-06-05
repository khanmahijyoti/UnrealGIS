// Copyright UnrealGIS. All Rights Reserved.
// Converts parsed OSM data into UE ProceduralMesh geometry.
#pragma once

#include "CoreMinimal.h"
#include "OSMTypes.h"

class UProceduralMeshComponent;

/** Geometry section ready for ProceduralMeshComponent. */
struct FGISMeshSection
{
	TArray<FVector> Vertices;
	TArray<int32>   Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> VertexColors;
};

/**
 * Builds mesh geometry from OSM data.
 * Creates separate mesh sections for buildings (walls + roofs), roads, and generic areas.
 */
class UNREALGIS_API FOSMMeshBuilder
{
public:
	FOSMMeshBuilder(const FOSMData& InData, const FOSMImportSettings& InSettings);

	/** Build all geometry. Call once after construction. */
	void Build();

	/** Apply built geometry to a ProceduralMeshComponent. */
	void ApplyToComponent(UProceduralMeshComponent* BuildingsMesh,
						  UProceduralMeshComponent* RoadsMesh,
						  UProceduralMeshComponent* AreasMesh);

	const FGISMeshSection& GetBuildingsSection() const { return BuildingsSection; }
	const FGISMeshSection& GetRoadsSection()     const { return RoadsSection; }
	const FGISMeshSection& GetAreasSection()     const { return AreasSection; }

private:
	const FOSMData& Data;
	FOSMImportSettings Settings;
	double OriginX = 0.0;
	double OriginY = 0.0;

	FGISMeshSection BuildingsSection;
	FGISMeshSection RoadsSection;
	FGISMeshSection AreasSection;

	/** Resolve a way's node IDs to world-space XY positions. Returns false if any node is missing. */
	bool ResolveWayPoints(const FOSMWay& Way, TArray<FVector>& OutPoints) const;

	/** Determine building height from tags, with fallback to settings. */
	float GetBuildingHeight(const FOSMWay& Way) const;

	/** Build an extruded 3D building from a closed polygon way. */
	void BuildBuilding(const TArray<FVector>& FloorPoly, float Height);

	/** Build a flat polygon (park, water, etc.). */
	void BuildArea(const TArray<FVector>& Poly, const FLinearColor& Color);

	/** Build a road strip along a polyline. */
	void BuildRoad(const TArray<FVector>& Path, float Width);

	/** Ear-clipping triangulation for a simple 2D polygon. */
	static bool TriangulatePolygon(const TArray<FVector>& Polygon, TArray<int32>& OutIndices);

	/** Helpers for ear-clipping. */
	static double Cross2D(const FVector& O, const FVector& A, const FVector& B);
	static bool IsPointInTriangle(const FVector& P, const FVector& A, const FVector& B, const FVector& C);
	static bool IsEar(const TArray<FVector>& Poly, int32 Prev, int32 Cur, int32 Next, const TArray<int32>& Indices);
};
