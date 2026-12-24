# Haydee 2 Reverse Engineering Notes

## Overview
Haydee 2 (and 3) use the HDAurora engine. All file formats that were text-based in Haydee 1 (`.mtl`, `.edith`, `.console`, `.sound`) are now binary `HD_CHUNK` containers.

## Documents
- [HD_CHUNK_FORMAT.md](HD_CHUNK_FORMAT.md) — Container format (magic, header, field entries, string table)
- [H2_EDITH_FORMAT.md](H2_EDITH_FORMAT.md) — .edith map file structure (actors, components, director, preview, graphite)
- [GRAPHITE_FORMAT.md](GRAPHITE_FORMAT.md) — Graphite node graph system (replaces H1 director graph)
- [H2_MTL_FORMAT.md](H2_MTL_FORMAT.md) — Material file format
- [H2_SCENE_FORMAT.md](H2_SCENE_FORMAT.md) — Scene file format (actors, components, 216 field types)
- [H2_MESH_FORMAT.md](H2_MESH_FORMAT.md) — Geometry/mesh file format
- [H2_SKIN_FORMAT.md](H2_SKIN_FORMAT.md) — Skeletal animation/skin format

## Key Differences from Haydee 1
1. **HD_DATA_TXT 300 → HD_CHUNK**: All text formats are now binary
2. **Director Graph → Graphite**: Completely replaced node system
3. **Bots**: No longer spawned via right-click menu; must spawn dynamic + attach bot model
4. **HDAurora engine**: New C++ engine (haydee.dll), not a port of haydee.dll
5. **.edith**: Binary format, not UTF-16LE text
6. **.mtl**: Binary format, not plain text

## Tools
- Python HD_CHUNK parser: `C:\Users\Can\AppData\Local\Temp\opencode\hdchunk_parse7.py`
- Python HD_CHUNK writer: `C:\Users\Can\AppData\Local\Temp\opencode\write_edith.py`
- Ghidra: `D:\multipurpose\ghidra_12.2_PUBLIC\`
- ImHex patterns: `D:\multipurpose\projects\eml-repo\edith2\patterns\`

## Status
- [x] HD_CHUNK container format cracked (read + write)
- [x] .mtl format fully parsed + writable
- [x] .mesh format partially parsed (60-byte vertices)
- [x] .skin format partially parsed (weights, binds, bone names)
- [x] .scene format partially parsed (nested actors/components, 216 field types)
- [x] .edith format fully parsed (actors, components, properties, graphite)
- [x] Graphite format partially parsed (node types, positions, links, properties)
- [x] .save format identified (HD_CHUNK, 3718 fields, 296 unique names)
- [x] .edith writer (binary generation) - round-trip verified (2 actors, 5 components, 104 fields)
- [ ] Full .scene parser (all component types)
- [ ] Graphite node/link full parsing
- [ ] H1 → H2 conversion tool
