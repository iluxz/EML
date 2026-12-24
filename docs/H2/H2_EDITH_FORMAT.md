# Haydee 2 .edith Format (HDAurora Engine)

## Overview
In Haydee 1, `.edith` files were UTF-16LE text (HD_DATA_TXT 300). In Haydee 2/3, they are binary `HD_CHUNK` containers. The structure is a flat field list where certain field names act as section markers.

## Top-Level Structure
```
edith: (null)          — type marker
content: (null)        — type marker
var: (null)            — variables section (often empty)
view: (null)           — view/camera section (often empty)
director: (null)       — director section (top-level, often empty)
preview: (JPEG)        — map preview image (131K+ bytes)
Actor: (null)          — actor marker (repeated N times, N = number of actors)
Actor: (null)
...
<actor data blocks follow>
```

## Actor Markers (Top-Level)
Before the actor data, there are N `Actor: (null)` markers (one per actor). These are **not** just count markers — each marker's offset field points to the corresponding actor's name in the string table.

- Field 6 (first Actor): type=0, offset=0 → str_table + 0 = "Actor098" (first actor's name)
- Field 7 (second Actor): type=0, offset=332 → str_table + 332 = "Actor099" (second actor's name)

So the string table starts with actor names, and the Actor markers reference them. This is like a table of contents.

For "edith", "content", "var", "view", "director" fields, type=0 and offset=0 means "no data" (section markers only).

## String Table Layout (CRITICAL)
The string table is **organized by actor**, not by field order. Each actor's data (name + matrices + properties) is stored as a contiguous block.

```
[str_table + 0]:     Actor098 name (13 bytes: 4 + 8 + 1)
[str_table + 13]:    Actor098 data (matrices, ints, etc.) — 319 bytes
[str_table + 332]:   Actor099 name (13 bytes)
[str_table + 345]:   Actor099 data — ...
...
[str_table + 327866]: preview JPEG (137748 bytes)
...
```

Actor markers' offsets point to their corresponding actor names. The offset for Actor N is the byte position of "ActorN" in the string table.

This means the writer must:
1. Build the string table with actor names and data in contiguous blocks
2. Set Actor marker offsets to point to actor names
3. Other fields (components, etc.) reference data within their actor's block

This is more complex than a simple field-by-field append. The data table is organized by entity, not by field. The number of markers equals the number of actors.

## Actor Structure
Each actor starts when a `name` field is immediately followed by a `frozen` field. Actor names can be any string (not just "ActorXXX").

```
name: "Actor098"       — actor name (ASCII)
frozen: 0/1            — frozen flag
local: [16 floats]     — local transform matrix (4x4)
freeze: [16 floats]    — freeze transform matrix (4x4)
serial: int            — serial number
enabled: 0/1           — enabled flag
editorOnly: 0/1        — editor-only flag
locked: 0/1            — locked flag
active: 0/1            — active flag
components: (null)     — components section marker
  <ComponentType>: (null)  — component marker
  name: "Mesh"         — component name
  enabled: 0/1
  editorOnly: 0/1
  expanded: 0/1
  selected: 0/1
  serial: int
  hidden: 0/1
  local: [16 floats]   — component local transform
  freeze: [16 floats]  — component freeze transform
  [component-specific properties...]
  <NextComponentType>: (null)
  ...
name: "Actor099"       — next actor (detected by name→frozen pattern)
...
```

## Actor Name Detection
Actor boundaries are detected by the pattern: `name` field followed by `frozen` field. Actor names can be any string. Common names: Actor098, LightBulb879, FormPipe16Bend966, PlayerHero, Camera, Head, etc.

## Component Types Observed (Main.edith)
| Type | Count | Description |
|------|-------|-------------|
| Form | 192 | Form/geometry component |
| StaticMesh | 83 | Static mesh component |
| Compound | 51 | Physics compound body |
| Rotate | 29 | Rotation component |
| Sprite | 8 | Sprite component |
| Collision | 7 | Collision component |
| StaticUnion | 5 | Combined mesh (union) |
| Skeleton | 3 | Skeleton component |
| Ragdoll | 3 | Ragdoll physics |
| Heap | 2 | Heap component |
| Interactive | 2 | Interactive component |
| View | 2 | View/camera component |
| PointLight | 2 | Point light |
| CSGFill | 1 | CSG fill |
| GI | 1 | Global illumination |
| Socket | 1 | Socket attachment |
| Reflection | 1 | Reflection probe |
| OnScene | 1 | Scene event |

## Key Differences from Haydee 1
- **No HD_DATA_TXT 300 header** — everything is binary HD_CHUNK
- **Director graph replaced by Graphite** — "Director" is now a component on actors, "graph" is a separate top-level section
- **Bots**: no longer spawn via right-click menu. Must spawn a dynamic + attach bot model
- **All component types are section markers** — no nested HD_CHUNKs, flat field list
- **Strings are UTF-16LE** for file paths, ASCII for names
- **Actor markers**: N "Actor" markers at top (count), then actor data blocks

## Director Section (Top-Level)
```
director: (null)       — section marker (often empty in simple maps)
```
Graphite graphs may be stored here or in a separate "graph" section.

## Graphite Section
See GRAPHITE_FORMAT.md for details. Graphs appear as:
```
graph: (null)          — section marker
x: int                 — graph editor X position
y: int                 — graph editor Y position
nodes: (null)          — node list follows
links: (null)          — link list follows
<node type names>      — ASCII strings: OnInteract, Branch, Enable, etc.
<node positions>       — x, y, index triplets
<node values>          — valueA, valueB, etc.
```

## Writing .edith Files
A Python writer has been implemented and verified with round-trip testing. The writer uses the same HD_CHUNK container format. Key points:
- Actor markers (N × "Actor") must be written first
- Actor data blocks follow, each starting with `name: ActorXXX`
- Component types are section markers
- Matrix fields (local, freeze) are 64 bytes (16 floats)
- String fields use length-prefixed ASCII or UTF-16LE
- The generated file parses back correctly with all fields intact
- Supports multiple actors with multiple components
- Tested with 2-actor, 2-component configuration (4031 bytes)

**Writer script:** `C:\Users\Can\AppData\Local\Temp\opencode\write_edith2.py` (template for multi-actor .edith files)


## Verified Stats (Main.edith)
- Total fields: 22586
- Actor markers: 260
- Actors parsed: 260
- Total components: 394
- Unique field names: 216+
