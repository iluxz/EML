# Haydee 2 .mesh Format (Geometry)

## Overview
Haydee 2 `.mesh` files use the same `HD_CHUNK` container format. They contain 3D mesh data (vertices and indices).

## Structure
Each .mesh file is a single HD_CHUNK with 6 fields:

| Field | Type/Size | Description |
|-------|-----------|-------------|
| mesh | 0 (null) | Type marker |
| numVerts | 4 (int) | Number of vertices |
| numInds | 4 (int) | Number of indices |
| bounds | 24 (6 floats) | Bounding box (min xyz + max xyz) |
| verts | variable (floats) | Vertex data (position, normal, uv, etc.) |
| inds | variable (floats) | Index data (stored as floats, read as uint32) |

## Vertex Layout
The vertex data is a flat array of floats. The stride and layout need to be determined per-mesh. From the Climber.mesh sample:
- numVerts: 33
- numInds: 132
- bounds: [-6.79, -3.12, -8.78] to [6.77, 9.55, 3.89]
- verts: large array of floats (positions, normals, UVs, etc.)
- inds: array of floats (should be read as uint32 indices)

## Notes
- Vertex stride is not fixed — needs to be determined from numVerts and total verts byte count
- Indices are stored as float32 but represent uint32 values (read as int, not float)
- The .mesh format is similar to Haydee 1's .mesh (which was also HD_CHUNK)
- File sizes range from ~2KB (simple meshes) to larger for complex geometry
- Mesh paths referenced in .scene/.edith files use backslash separators: `Actors\Shuttle\FloorEnd.mesh`
