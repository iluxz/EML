# Haydee 2 .mtl Format (Material)

## Overview
In Haydee 1, `.mtl` files were plain text (HD_DATA_TXT 300). In Haydee 2, they are binary `HD_CHUNK` containers.

## Structure
Each .mtl file is a single HD_CHUNK with 8-10 fields.

## Fields
| Field | Type/Size | Description |
|-------|-----------|-------------|
| material | 0 (null) | Type marker |
| type | 4 (int) | Material type (0 = standard) |
| twoSided | 4 (int) | Two-sided flag (0/1) |
| width | 4 (float) | Texture width (e.g. 64.0) |
| height | 4 (float) | Texture height (e.g. 64.0) |
| autouv | 4 (int) | Auto-UV flag (0/1) |
| diffuseMap | 32 (UTF-16LE str) | Diffuse texture path (e.g. "Terrain_D.png") |
| emissionMap | 26 (UTF-16LE str) | Emission texture path (e.g. "Area_E.png") |
| speculars | 12 (3 floats) | Specular values (e.g. [1.0, 1.0, 1.0]) |
| surface | 9 (ASCII str) | Surface type (e.g. "Wood", "Default") |

## Example (Area.mtl)
```
material: (null)
type: int=1 float=1.4e-45
twoSided: int=1 float=1.4e-45
width: int=1115684864 float=64.0
height: int=1115684864 float=64.0
autouv: int=0 float=0.0
diffuseMap: utf16="Terrain_D.png" (len=13)
emissionMap: utf16="Area_E.png" (len=10)
speculars: floats=[1.0, 1.0, 1.0]
surface: ascii="Wood" (len=4)
```

## Notes
- Not all materials have all fields (Default.mtl has 8 fields, no diffuseMap/emissionMap)
- Texture paths are relative to the game's texture directory
- Surface types observed: "Wood", "Default"
- The `type` field value (0/1) likely indicates material category
