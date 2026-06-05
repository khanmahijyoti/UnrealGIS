// Copyright UnrealGIS. All Rights Reserved.
// Coordinate transforms: WGS84 lon/lat → UE world coordinates.
// Uses Web Mercator projection formulas from BlenderGIS (GRS80 ellipsoid).
#pragma once

#include "CoreMinimal.h"

/**
 * Handles geographic coordinate transforms.
 * Converts WGS84 lon/lat to local UE world coordinates centred on a given origin.
 */
class UNREALGIS_API FGeoCoordinates
{
public:
	/** GRS80 equatorial radius (metres). */
	static constexpr double GRS80_A = 6378137.0;
	/** GRS80 equatorial perimeter (metres). */
	static constexpr double GRS80_Perimeter = 2.0 * PI * GRS80_A; // ~40075016.69
	/** Metres per degree at equator. */
	static constexpr double MetresPerDegree = GRS80_Perimeter / 360.0; // ~111319.49

	/**
	 * Convert lon/lat (WGS84) to Web Mercator (EPSG:3857) in metres.
	 * Same formula used by BlenderGIS core/proj/reproj.py lonLatToWebMerc().
	 */
	static void LonLatToWebMercator(double Lon, double Lat, double& OutX, double& OutY)
	{
		OutX = Lon * MetresPerDegree;
		double LatRad = FMath::DegreesToRadians(Lat);
		// Mercator latitude in degrees, then to metres
		double MercLat = FMath::RadiansToDegrees(FMath::Loge(FMath::Tan(PI / 4.0 + LatRad / 2.0)));
		OutY = MercLat * MetresPerDegree;
	}

	/**
	 * Convert lon/lat to UE world position (cm) relative to an origin.
	 * @param Lon, Lat   Geographic coordinates.
	 * @param OriginX, OriginY  Mercator origin (metres).
	 * @param Scale      World scale (default 100 = 1m ↔ 100 UE units / cm).
	 */
	static FVector LonLatToWorld(double Lon, double Lat, double OriginX, double OriginY, double Scale = 100.0)
	{
		double MercX, MercY;
		LonLatToWebMercator(Lon, Lat, MercX, MercY);
		// UE: X=East, Y=North, Z=Up (left-handed).  OSM: X=East, Y=North.
		return FVector(
			(MercX - OriginX) * Scale,
			(MercY - OriginY) * Scale,
			0.0
		);
	}

	/** Compute Mercator origin from bounding box centre. */
	static void BoundsToOrigin(double MinLon, double MinLat, double MaxLon, double MaxLat,
							   double& OutOriginX, double& OutOriginY)
	{
		double CenterLon = (MinLon + MaxLon) * 0.5;
		double CenterLat = (MinLat + MaxLat) * 0.5;
		LonLatToWebMercator(CenterLon, CenterLat, OutOriginX, OutOriginY);
	}
};
