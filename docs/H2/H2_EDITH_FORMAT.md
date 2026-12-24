# Haydee 2 .edith Format (HDAurora Engine)

## Overview
In Haydee 1, `.edith` files were UTF-16LE text (HD_DATA_TXT 300). In Haydee 2/3, they are binary `HD_CHUNK` containers. The structure is a flat field list where certain field names act as section markers.

## Top-Level Structure
```
edith: (null)          — type marker
content: (null)        — type marker
var: (null)            — variables section
view: (null)           — view/camera section
director: (null)       — director section (top-level, often empty)
preview: (JPEG)        — map preview image (131K+ bytes)
Actor: (null)          — actor entry (repeated thousands of times)
Actor: (null)
...
```

## Actor Structure
Each actor is a sequence of fields following an `Actor` marker:
```
Actor: (null)          — section marker
name: "ActorName"      — actor name
local: [16 floats]     — local transform matrix (4x4)
enabled: 1/0           — enabled flag
serial: int            — serial number
locked: 0/1            — locked flag
active: 0/1            — active flag
components: (null)     — components section marker
  StaticMesh: (null)   — component type marker
  local: [16 floats]   — component local transform
  global: [16 floats]   — component global transform
  name: "Mesh"         — component name
  enabled: 1/0
  serial: int
  mesh: "Actors\...\Mesh.mesh"  — mesh file path (UTF-16LE)
  material: "Textures\...\Mat.mtl" — material file path (UTF-16LE)
  group: int
  mask: int
  occlude: int
  caching: int
  color: int (-1 = default)
  colorMid: int
  colorBack: int
  colorEmi: int
  StaticUnion: (null)  — another component type
  Collision: (null)    — collision component
  Interactive: (null)  — interactive component
  Compound: (null)     — compound component
  Director: (null)     — director/graphite component
  Sprite: (null)       — sprite component
  Form: (null)         — form component
  Ragdoll: (null)      — ragdoll component
  SkinMesh: (null)     — skin mesh component
  Socket: (null)       — socket component
```

## Key Differences from Haydee 1
- **No HD_DATA_TXT 300 header** — everything is binary HD_CHUNK
- **Director graph replaced by Graphite** — "Director" is now a component on actors, "graph" is a separate top-level section
- **Bots**: no longer spawn via right-click menu. Must spawn a dynamic actor and attach a bot model component
- **All component types are section markers** — no nested HD_CHUNKs, flat field list
- **Strings are UTF-16LE** for file paths, ASCII for names

## Director Section (Top-Level)
```
director: (null)       — section marker (often empty in simple maps)
```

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

## Preview
Field `preview` contains JPEG image data (starts with `FF D8 FF E0`).

## Component Types Observed
- StaticMesh, StaticUnion, Collision, Interactive, Compound
- Director, Sprite, Form, Ragdoll, SkinMesh, Socket
- Sound, Travel (from H1, may still exist)

## File Size Reference
- Main.edith: 1.5 MB (22586 fields)
- N7_SEC_Shuttle.scene: 2.2 MB (7458 fields)
- Area.mtl: 607 bytes (10 fields)
