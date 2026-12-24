# Haydee 2 HD_CHUNK Container Format

## Overview
Haydee 2 (and 3) use the HDAurora engine. **All** file formats that were text-based in Haydee 1 (`.mtl`, `.edith`, `.console`, `.sound`) are now binary `HD_CHUNK` containers. Only `.wav` and `.exe` remain standard formats.

## Magic
```
HD_CHUNK (8 bytes: 48 44 5f 43 48 55 4e 4b)
```

## Header (28 bytes total)
| Offset | Size | Value | Description |
|--------|------|-------|-------------|
| 0x00 | 8 | `HD_CHUNK` | Magic bytes |
| 0x08 | 1 | `00` | Null byte |
| 0x09 | 7 | `CC CC CC CC CC CC CC` | Padding |
| 0x10 | 4 | val1 | Unknown (often 100) |
| 0x14 | 4 | num_fields | Number of field entries |
| 0x18 | 4 | val3 | Unknown (often string table size) |

## Field Entries
Each field is **48 bytes (0x30)**, starting at offset `0x1C`.

| Offset within entry | Size | Description |
|---------------------|------|-------------|
| 0x00 | 32 | Field name: null-terminated ASCII, padded with `0xCD` |
| 0x20 | 4 | Type/size: byte size of value data in string table |
| 0x24 | 4 | Offset: byte offset into string table |
| 0x28 | 8 | Padding (`0xCD`) |

## String Table
Starts at `0x1C + num_fields * 0x30`.

Values are stored based on the type/size field:
- **Type 0**: No value (null/none)
- **Type 4**: 4 bytes — int32 or float32 (little-endian). Interpretation depends on field name.
- **Type 9**: ASCII string — 4-byte length prefix + chars + null terminator (9 bytes total)
- **Type 12**: 12 bytes — 3 floats (little-endian)
- **Type 26**: UTF-16LE string — 4-byte length prefix (char count) + chars×2 + 2-byte null terminator
- **Type 32**: UTF-16LE string (same format, larger)

String types are distinguished by checking for null bytes between characters (UTF-16LE characteristic).

## Nested Structure
HD_CHUNK is **recursive**. Container fields (type=0, name="Actor", "StaticMesh", "Director", "graph", etc.) act as section markers. The following fields until the next marker belong to that section.

## Confirmed Working Formats
- `.mtl` (materials) — 8-10 fields: material, type, twoSided, width, height, autouv, diffuseMap, emissionMap, speculars, surface
- `.mesh` (geometry) — 6 fields: mesh, numVerts, numInds, bounds, verts, inds
- `.scene` (scenes) — 7458+ fields: actors, components, transforms, etc.
- `.edith` (maps) — 22586+ fields: actors, components, director, graph, preview (JPEG)
- `.edith` uses same format as `.scene` but with additional fields (director, graph, preview, var, view, content)

## Tools
- Python parser: `hdchunk_parse7.py` (reads .mtl, .mesh, .scene, .edith)
- Python writer: `write_mtl2.py` (writes .mtl, round-trip verified)
- Ghidra: `D:\multipurpose\ghidra_12.2_PUBLIC\` (for decompilation if needed)
- ImHex patterns: `D:\multipurpose\projects\eml-repo\edith2\patterns\`
