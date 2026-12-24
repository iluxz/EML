# Haydee 2 Graphite Format

## Overview
Graphite is Haydee 2's replacement for Haydee 1's Director Graph system. It is a node-based visual scripting system stored within `.edith` map files. Unlike H1's director graph (which used `link { input X Toggle; output Y OnInteract; }` syntax), Graphite uses a flat field list with section markers.

## Location in .edith
Graphite data appears as `graph:` sections within the .edith file. Multiple graphs can exist in a single map. The "Director" component on actors links them to graphs.

## Graph Section Structure
A complete Graphite graph section contains:

1. **Header**: `graph` marker, `x`/`y` (graph editor canvas position)
2. **Section markers**: `nodes` and `links`
3. **Node type definitions**: ASCII strings listing node types used (OnInteract, Branch, Enable, SoundFX, etc.) — each appears once
4. **Node instances**: Each node has:
   - `x`, `y` (int): position in graph editor
   - `index` (int): node index (0-based)
   - Optional properties: `valueA`, `valueB`, `target`, `class`, `count`, `pLocate`, `sound`, `event`, `default`, `priority`, `time`, `radius`, `magnitude`, `duration`, `target`, `pin`, `outputEx`, `sync`, `bLocal`, `bWrite`, `bLogic`, `bReady`, `color`, `colorMid`, `colorBack`, `colorEmi`, `looped`, `overlap`
5. **Node properties**: Various property references and values
6. **Link markers**: N × `link` (count)
7. **Link data**: N pairs of `input` + `output` (interleaved)

## Node Type Definitions
Common node types found in H2 maps:
- `OnInteract` — triggered by interaction
- `Branch` — conditional branching
- `Enable` / `Disable` — enable/disable actors
- `Delay` — time delay
- `SoundFX` / `rSound` — sound playback
- `vOrigin` — origin vector
- `pLocate` — locate property
- `Warp` / `OnWarp` — warp events
- `SpeakerPlay` — play speaker sound
- `Play` — play action
- `View` — view control
- `OnLock` / `OnGeneric` / `OnTouch` / `OnScene` — event triggers
- `Fade` — fade effect
- `Dialogue` / `DialogueNode` / `DialogueCaption` / `DialogueTopic` — dialogue system
- `Achieve` — achievement trigger
- `Activate` — activation
- `ShakeFX` — shake effect
- `LightTune` — light tuning
- `BackgroundFX` — background effects
- `Tremor` — tremor effect
- `Generic` — generic action
- `mString` / `sEqual` / `mItem` / `mClass` / `mFree` / `mGive` — string/item operations
- `pInvoker` — property invoker
- `bLogic` / `bLocal` / `bWrite` / `bReady` — boolean logic

## Node Instance Format
Each node is represented by 3 consecutive fields:
```
x: int    (editor X position)
y: int    (editor Y position)
index: int (node index, 0-based)
```

## Link Entries (Detailed)
Graphite stores links in a specific format:

1. **Section marker**: `links: (null)` — declared upfront
2. **Link markers**: N × `link: (null)` — one per link (count)
3. **Link data**: N pairs of `input` + `output` (interleaved)

**Input field format:** int32 (node index) + int32 (pin index) + ASCII string (pin name, null-terminated)
- Example: `06 00 00 00 05 00 00 00 49 6e 70 75 74 00` = node=6, pin=5, name="Input"

**Output field format:** int32 (node index) + int32 (pin index) + ASCII string (pin name, null-terminated)
- Example: `00 00 00 00 07 00 00 00 4f 6e 41 70 70 6c 79 00` = node=0, pin=7, name="OnApply"

So links are: input node index → input pin, output node index → output pin, with pin names for identification.

## Property References (pObj, pBool, pLocate, etc.)
Property references link graph nodes to actor/component properties:
- `pLocate`: property location (ASCII string, e.g. "Interactive", "HandSoundR", "pLocate")
- `target`: target actor name (ASCII string)
- `class`: class name (ASCII string, e.g. "CreeperHandR")
- `sound`: sound file path (UTF-16LE)
- `event`: event name (ASCII string)
- `valueA`, `valueB`: values (type=6, raw data)
- `count`: count value (int)
- `default`: default value
- `priority`, `time`, `radius`, `magnitude`, `duration`: numeric parameters
- `pin`: pin name (ASCII string)
- `outputEx`: output expression
- `sync`: sync flag (0/1)
- `bLocal`, `bWrite`, `bLogic`, `bReady`: boolean flags
- `color`, `colorMid`, `colorBack`, `colorEmi`: color values
- `looped`: loop flag (0/1)
- `overlap`: overlap flag

## Node Property Types (by byte size)
| Type (bytes) | Description |
|-------------|-------------|
| 0 | null (no value) |
| 4 | int32 or float32 |
| 6 | 2 int32s or raw data |
| 8 | 2 ints (target field) |
| 9-24 | ASCII string (length-prefixed, null-terminated) |
| 48 | UTF-16LE string (lockImage) |
| 56 | UTF-16LE string (sound) |
| 62/64/66/68/78 | UTF-16LE string (mesh, skin, material, skeleton, ragdoll) |
| 64 | 16 floats (4x4 matrix: local/freeze) |
| 4704 | raw data (data field) |

## Multiple Graphs
A single .edith file can contain multiple Graphite graphs. Each graph is a separate `graph:` section with its own nodes and links.

## Graph Editor Coordinates
The `x` and `y` values on the `graph:` line are the graph editor canvas offset (viewport position), not node positions. Individual nodes have their own `x`/`y` coordinates.

## "Director" Component
In H2, "Director" is a component type on actors (like StaticMesh, Collision, etc.). It links an actor to a Graphite graph. The component has:
```
Director: (null)   — component marker
name: "Mesh"       — component name
enabled: 1/0       — enabled flag
editorOnly: 0/1    — editor-only flag
```

## Key Differences from H1 Director Graph
- H1: `link { input X Toggle; output Y OnInteract; }` syntax in .edith text
- H2: flat field list with section markers (graph, nodes, links)
- H1: graph attached to actors via direct references
- H2: "Director" component on actors, "graph" as separate top-level section
- H1: simple input/output node connections
- H2: complex node types with property references (pObj, pBool, pLocate, etc.)

## Notes
- The Graphite format is significantly more complex than H1's director graph
- Property references (pObj, pBool, pLocate) link graph nodes to actor properties
- A parsed graph section contains ~396 fields for a moderately complex map
- Full node/link parsing is now understood; remaining work is building a parser/writer
