// Copyright UnrealGIS. All Rights Reserved.
#include "OSMMeshBuilder.h"
#include "GeoCoordinates.h"
#include "ProceduralMeshComponent.h"

// ---------- Tag lists (mirrors BlenderGIS closedWaysArePolygons) ----------
static const TArray<FString> PolygonTags = {
	TEXT("aeroway"), TEXT("amenity"), TEXT("boundary"), TEXT("building"),
	TEXT("craft"), TEXT("geological"), TEXT("historic"), TEXT("landuse"),
	TEXT("leisure"), TEXT("military"), TEXT("natural"), TEXT("office"),
	TEXT("place"), TEXT("shop"), TEXT("sport"), TEXT("tourism")
};

static const TArray<FString> AreaTags = {
	TEXT("landuse"), TEXT("leisure"), TEXT("natural"), TEXT("water"),
	TEXT("waterway"), TEXT("amenity"), TEXT("tourism")
};

static const TArray<FString> RoadTags = {
	TEXT("highway")
};

// ---------- Constructor ----------
FOSMMeshBuilder::FOSMMeshBuilder(const FOSMData& InData, const FOSMImportSettings& InSettings)
	: Data(InData), Settings(InSettings)
{
	FGeoCoordinates::BoundsToOrigin(
		Data.Bounds.MinLon, Data.Bounds.MinLat,
		Data.Bounds.MaxLon, Data.Bounds.MaxLat,
		OriginX, OriginY);
}

// ---------- Resolve way node IDs → world positions ----------
bool FOSMMeshBuilder::ResolveWayPoints(const FOSMWay& Way, TArray<FVector>& OutPoints) const
{
	OutPoints.Reset();
	OutPoints.Reserve(Way.NodeIds.Num());
	for (int64 NodeId : Way.NodeIds)
	{
		const FOSMNode* Node = Data.Nodes.Find(NodeId);
		if (!Node) return false;
		OutPoints.Add(FGeoCoordinates::LonLatToWorld(
			Node->Longitude, Node->Latitude, OriginX, OriginY, Settings.WorldScale));
	}
	return OutPoints.Num() > 0;
}

// ---------- Determine building height ----------
float FOSMMeshBuilder::GetBuildingHeight(const FOSMWay& Way) const
{
	// 1) Try "height" tag
	if (const FString* HTag = Way.Tags.Find(TEXT("height")))
	{
		FString Cleaned = *HTag;
		Cleaned.ReplaceInline(TEXT(","), TEXT("."));
		// Strip units
		Cleaned.TrimStartAndEndInline();
		float Val = FCString::Atof(*Cleaned);
		if (Val > 0.f) return Val * Settings.WorldScale; // tag is metres → convert to cm
	}
	// 2) Try "building:levels"
	if (const FString* LTag = Way.Tags.Find(TEXT("building:levels")))
	{
		int32 Levels = FCString::Atoi(**LTag);
		if (Levels > 0) return Levels * Settings.LevelHeight;
	}
	// 3) Default + random variation
	float H = Settings.DefaultBuildingHeight;
	if (Settings.RandomHeightVariation > 0.f)
	{
		H += FMath::FRandRange(-Settings.RandomHeightVariation, Settings.RandomHeightVariation);
		H = FMath::Max(H, Settings.LevelHeight); // at least 1 level
	}
	return H;
}

// ---------- Build all ----------
void FOSMMeshBuilder::Build()
{
	int32 BuildingCount = 0, RoadCount = 0, AreaCount = 0;

	for (const FOSMWay& Way : Data.Ways)
	{
		TArray<FVector> Points;
		if (!ResolveWayPoints(Way, Points)) continue;

		bool bIsClosed = Way.IsClosed();
		bool bIsBuilding = Way.Tags.Contains(TEXT("building"));
		bool bIsRoad = Way.HasAnyTag(RoadTags);
		bool bIsArea = !bIsBuilding && bIsClosed && Way.HasAnyTag(AreaTags);

		if (bIsBuilding && bIsClosed && Settings.bImportBuildings)
		{
			// Remove duplicate closing node
			if (Points.Num() >= 4) Points.Pop();
			if (Points.Num() >= 3)
			{
				float Height = Settings.bExtrudeBuildings ? GetBuildingHeight(Way) : 0.f;
				BuildBuilding(Points, Height);
				BuildingCount++;
			}
		}
		else if (bIsRoad && !bIsClosed && Settings.bImportRoads)
		{
			if (Points.Num() >= 2)
			{
				BuildRoad(Points, Settings.RoadWidth);
				RoadCount++;
			}
		}
		else if (bIsArea && Settings.bImportAreas)
		{
			if (Points.Num() >= 4) Points.Pop(); // remove closing duplicate
			if (Points.Num() >= 3)
			{
				FLinearColor Color = FLinearColor(0.25f, 0.6f, 0.2f, 1.f); // green
				if (Way.Tags.Contains(TEXT("water")) || Way.Tags.Contains(TEXT("waterway")))
					Color = FLinearColor(0.15f, 0.35f, 0.65f, 1.f); // blue
				BuildArea(Points, Color);
				AreaCount++;
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("UnrealGIS: Built %d buildings, %d roads, %d areas."),
		BuildingCount, RoadCount, AreaCount);
}

// ---------- Build extruded building ----------
void FOSMMeshBuilder::BuildBuilding(const TArray<FVector>& FloorPoly, float Height)
{
	const int32 N = FloorPoly.Num();
	if (N < 3) return;

	FGISMeshSection& S = BuildingsSection;
	const int32 BaseVert = S.Vertices.Num();
	FLinearColor WallColor(0.72f, 0.69f, 0.63f, 1.f);  // warm concrete
	FLinearColor RoofColor(0.45f, 0.42f, 0.40f, 1.f);   // darker roof

	// --- Walls (quad strip) ---
	for (int32 i = 0; i < N; i++)
	{
		int32 Next = (i + 1) % N;
		const FVector& A = FloorPoly[i];
		const FVector& B = FloorPoly[Next];
		FVector ATop = A + FVector(0, 0, Height);
		FVector BTop = B + FVector(0, 0, Height);

		// Wall normal: outward-facing
		FVector Edge = B - A;
		FVector Normal = FVector::CrossProduct(Edge, FVector::UpVector).GetSafeNormal();

		int32 Vi = S.Vertices.Num();
		S.Vertices.Append({ A, B, BTop, ATop });
		S.Normals.Append({ Normal, Normal, Normal, Normal });
		S.UVs.Append({ {0,1}, {1,1}, {1,0}, {0,0} });
		S.VertexColors.Append({ WallColor, WallColor, WallColor, WallColor });
		// Two triangles per quad (wound Clockwise for Unreal Engine)
		S.Triangles.Append({ Vi, Vi+2, Vi+1, Vi, Vi+3, Vi+2 });
	}

	// --- Roof (triangulated polygon) ---
	TArray<FVector> RoofPoly;
	RoofPoly.Reserve(N);
	for (const FVector& V : FloorPoly)
		RoofPoly.Add(V + FVector(0, 0, Height));

	TArray<int32> TriIndices;
	if (TriangulatePolygon(RoofPoly, TriIndices))
	{
		int32 RoofBase = S.Vertices.Num();
		for (const FVector& V : RoofPoly)
		{
			S.Vertices.Add(V);
			S.Normals.Add(FVector::UpVector);
			S.UVs.Add(FVector2D(V.X * 0.01, V.Y * 0.01));
			S.VertexColors.Add(RoofColor);
		}
		for (int32 Idx : TriIndices)
			S.Triangles.Add(RoofBase + Idx);
	}

	// --- Floor (optional, usually not visible) ---
	// Skipped for performance
}

// ---------- Build road strip ----------
void FOSMMeshBuilder::BuildRoad(const TArray<FVector>& Path, float Width)
{
	const int32 N = Path.Num();
	if (N < 2) return;

	FGISMeshSection& S = RoadsSection;
	FLinearColor RoadColor(0.22f, 0.22f, 0.24f, 1.f); // dark asphalt
	float HalfW = Width * 0.5f;
	float RoadZ = 1.0f; // slight elevation to avoid z-fighting with ground

	TArray<FVector> Left, Right;
	Left.SetNum(N);
	Right.SetNum(N);

	for (int32 i = 0; i < N; i++)
	{
		// Compute perpendicular direction
		FVector Dir;
		if (i == 0)
			Dir = (Path[1] - Path[0]).GetSafeNormal();
		else if (i == N - 1)
			Dir = (Path[N-1] - Path[N-2]).GetSafeNormal();
		else
			Dir = ((Path[i] - Path[i-1]).GetSafeNormal() + (Path[i+1] - Path[i]).GetSafeNormal()).GetSafeNormal();

		FVector Perp = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
		Left[i]  = Path[i] - Perp * HalfW + FVector(0, 0, RoadZ);
		Right[i] = Path[i] + Perp * HalfW + FVector(0, 0, RoadZ);
	}

	int32 Base = S.Vertices.Num();
	for (int32 i = 0; i < N; i++)
	{
		float U = (float)i / (float)(N - 1);
		S.Vertices.Add(Left[i]);
		S.Normals.Add(FVector::UpVector);
		S.UVs.Add(FVector2D(U, 0.f));
		S.VertexColors.Add(RoadColor);

		S.Vertices.Add(Right[i]);
		S.Normals.Add(FVector::UpVector);
		S.UVs.Add(FVector2D(U, 1.f));
		S.VertexColors.Add(RoadColor);
	}

	for (int32 i = 0; i < N - 1; i++)
	{
		int32 BL = Base + i * 2;
		int32 BR = BL + 1;
		int32 TL = BL + 2;
		int32 TR = BL + 3;
		S.Triangles.Append({ BL, TL, BR, BR, TL, TR });
	}
}

// ---------- Build flat area polygon ----------
void FOSMMeshBuilder::BuildArea(const TArray<FVector>& Poly, const FLinearColor& Color)
{
	TArray<int32> TriIndices;
	if (!TriangulatePolygon(Poly, TriIndices)) return;

	FGISMeshSection& S = AreasSection;
	int32 Base = S.Vertices.Num();
	float AreaZ = 0.5f;
	for (const FVector& V : Poly)
	{
		S.Vertices.Add(V + FVector(0, 0, AreaZ));
		S.Normals.Add(FVector::UpVector);
		S.UVs.Add(FVector2D(V.X * 0.01, V.Y * 0.01));
		S.VertexColors.Add(Color);
	}
	for (int32 Idx : TriIndices)
		S.Triangles.Add(Base + Idx);
}

// ---------- Ear-clipping polygon triangulation ----------
double FOSMMeshBuilder::Cross2D(const FVector& O, const FVector& A, const FVector& B)
{
	return (double)(A.X - O.X) * (double)(B.Y - O.Y) - (double)(A.Y - O.Y) * (double)(B.X - O.X);
}

bool FOSMMeshBuilder::IsPointInTriangle(const FVector& P, const FVector& A, const FVector& B, const FVector& C)
{
	double d1 = Cross2D(A, B, P);
	double d2 = Cross2D(B, C, P);
	double d3 = Cross2D(C, A, P);
	bool HasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
	bool HasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);
	return !(HasNeg && HasPos);
}

bool FOSMMeshBuilder::IsEar(const TArray<FVector>& Poly, int32 Prev, int32 Cur, int32 Next, const TArray<int32>& Indices)
{
	const FVector& A = Poly[Indices[Prev]];
	const FVector& B = Poly[Indices[Cur]];
	const FVector& C = Poly[Indices[Next]];

	// Must be convex (counter-clockwise cross > 0)
	if (Cross2D(A, B, C) <= 0.0) return false;

	// No other vertex inside this triangle
	for (int32 i = 0; i < Indices.Num(); i++)
	{
		if (i == Prev || i == Cur || i == Next) continue;
		if (IsPointInTriangle(Poly[Indices[i]], A, B, C)) return false;
	}
	return true;
}

bool FOSMMeshBuilder::TriangulatePolygon(const TArray<FVector>& Polygon, TArray<int32>& OutIndices)
{
	const int32 N = Polygon.Num();
	if (N < 3) return false;

	OutIndices.Reset();

	// Determine winding order (signed area)
	double SignedArea = 0.0;
	for (int32 i = 0; i < N; i++)
	{
		int32 Next = (i + 1) % N;
		SignedArea += (double)Polygon[i].X * (double)Polygon[Next].Y;
		SignedArea -= (double)Polygon[Next].X * (double)Polygon[i].Y;
	}

	// Build index list (CCW order needed)
	TArray<int32> Indices;
	Indices.SetNum(N);
	if (SignedArea >= 0)
	{
		for (int32 i = 0; i < N; i++) Indices[i] = i;
	}
	else
	{
		for (int32 i = 0; i < N; i++) Indices[i] = N - 1 - i;
	}

	int32 Remaining = N;
	int32 FailSafe = Remaining * 3; // prevent infinite loops on degenerate polygons

	int32 Cur = 0;
	while (Remaining > 2 && FailSafe > 0)
	{
		FailSafe--;
		int32 Prev = (Cur + Remaining - 1) % Remaining;
		int32 Next = (Cur + 1) % Remaining;

		if (IsEar(Polygon, Prev, Cur, Next, Indices))
		{
			// Add indices in CW order (Prev -> Next -> Cur) instead of CCW (Prev -> Cur -> Next) for Unreal Engine
			OutIndices.Add(Indices[Prev]);
			OutIndices.Add(Indices[Next]);
			OutIndices.Add(Indices[Cur]);
			Indices.RemoveAt(Cur);
			Remaining--;
			if (Cur >= Remaining) Cur = 0;
		}
		else
		{
			Cur = (Cur + 1) % Remaining;
		}
	}

	return OutIndices.Num() >= 3;
}

// ---------- Apply to ProceduralMeshComponents ----------
void FOSMMeshBuilder::ApplyToComponent(UProceduralMeshComponent* BuildingsMesh,
										UProceduralMeshComponent* RoadsMesh,
										UProceduralMeshComponent* AreasMesh)
{
	auto ApplySection = [](UProceduralMeshComponent* Comp, const FGISMeshSection& Section, int32 SectionIdx)
	{
		if (!Comp || Section.Vertices.Num() == 0) return;
		Comp->CreateMeshSection_LinearColor(
			SectionIdx,
			Section.Vertices,
			Section.Triangles,
			Section.Normals,
			Section.UVs,
			Section.VertexColors,
			TArray<FProcMeshTangent>(),
			true // collision
		);
	};

	ApplySection(BuildingsMesh, BuildingsSection, 0);
	ApplySection(RoadsMesh, RoadsSection, 0);
	ApplySection(AreasMesh, AreasSection, 0);
}
