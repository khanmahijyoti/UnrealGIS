// Copyright UnrealGIS. All Rights Reserved.
// XML parser for OpenStreetMap .osm files.
#pragma once

#include "CoreMinimal.h"
#include "OSMTypes.h"

/**
 * Parses OSM XML files into FOSMData.
 * Supports both local .osm files exported from JOSM and Overpass API XML responses.
 */
class UNREALGIS_API FOSMParser
{
public:
	/**
	 * Parse an OSM XML file from disk.
	 * @param FilePath  Absolute path to the .osm file.
	 * @param OutData   Filled with parsed nodes, ways, relations.
	 * @return true on success.
	 */
	static bool ParseFile(const FString& FilePath, FOSMData& OutData);

	/**
	 * Parse an OSM XML string in memory.
	 * @param XmlContent  Raw XML content.
	 * @param OutData     Filled with parsed data.
	 * @return true on success.
	 */
	static bool ParseString(const FString& XmlContent, FOSMData& OutData);
};
