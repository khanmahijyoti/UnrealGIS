# UnrealGIS – OSM Map Importer for Unreal Engine 5.6

Import OpenStreetMap (.osm) XML files directly into Unreal Engine and generate 3D city maps with extruded buildings, roads, and natural areas.

## Features

- **OSM XML Parsing** — Reads nodes, ways, and relations from standard `.osm` files (exported from JOSM, Overpass API, etc.)
- **Building Generation** — Closed ways tagged `building=*` are extruded to 3D with height from:
  - `height` tag (metres)
  - `building:levels` tag × level height
  - Configurable default + random variation
- **Road Generation** — Highway ways rendered as flat strip meshes with configurable width
- **Area Generation** — Parks, water bodies, and landuse polygons rendered as flat coloured meshes
- **Coordinate Projection** — WGS84 lon/lat → Web Mercator → UE world coordinates (centred on map bounds)
- **Editor Integration** — Top-level **GIS** menu → **Import OSM File** with settings dialog

## Installation

1. Copy the `UnrealGIS` folder into your UE project's `Plugins/` directory:
   ```
   YourProject/
   └── Plugins/
       └── UnrealGIS/
           ├── UnrealGIS.uplugin
           └── Source/
   ```
2. Regenerate project files (right-click `.uproject` → "Generate Visual Studio Project Files")
3. Build the project
4. Enable the plugin in **Edit → Plugins → Geospatial → UnrealGIS**

## Usage

1. In the editor, go to **GIS → Import OSM File (.osm)**
2. Select your `.osm` file
3. Configure import settings:
   - Toggle buildings / roads / areas
   - Set default building height, level height, height variation
   - Set road width and world scale
4. Click **Import**
5. An `AOSMMapActor` will be spawned with three `ProceduralMeshComponent` children:
   - **Buildings** — Walls + triangulated roofs
   - **Roads** — Strip meshes along highway paths
   - **Areas** — Flat polygons (green for parks, blue for water)

## Getting OSM Data

### From JOSM
1. Download [JOSM](https://josm.openstreetmap.de/)
2. Navigate to your area of interest
3. Download data (Ctrl+Shift+Down)
4. Save as `.osm` (File → Save As)

### From Overpass API
Use the [Overpass Turbo](https://overpass-turbo.eu/) web interface:
```
[out:xml][bbox:{{bbox}}];
(way["building"];way["highway"];);
(._;>;);
out;
```
Export the result as `.osm` XML.

## Architecture

```
UnrealGIS.uplugin
├── Source/UnrealGIS/          (Runtime module)
│   ├── OSMTypes.h             — Data structures (FOSMNode, FOSMWay, FOSMData, etc.)
│   ├── OSMParser.h/cpp        — XML parser using FXmlFile
│   ├── GeoCoordinates.h       — WGS84 → Web Mercator → UE world coords
│   ├── OSMMeshBuilder.h/cpp   — Geometry generation (buildings, roads, areas)
│   └── OSMMapActor.h/cpp      — Actor that owns the generated map
└── Source/UnrealGISEditor/    (Editor module)
    └── UnrealGISEditorModule  — GIS menu + import dialog
```

## Import Settings

| Setting | Default | Description |
|---------|---------|-------------|
| Default Height | 1200 cm | Building height when no OSM tag is present |
| Level Height | 300 cm | Per-level height for `building:levels` tag |
| Height Variation | 400 cm | Random ± variation on default height |
| Road Width | 600 cm | Strip width for highway ways |
| World Scale | 100 | Scale factor (100 = 1 metre → 100 UE units) |

## Materials

The plugin uses **vertex colours** by default. To get proper lit materials:
1. Create a Material that reads the **Vertex Color** node
2. Assign it to the ProceduralMeshComponents on the spawned actor

## License

This plugin is independently developed and does not contain GPL-licensed code from BlenderGIS. The algorithms are reimplemented from public standards (OSM XML spec, Web Mercator projection, ear-clipping triangulation).
