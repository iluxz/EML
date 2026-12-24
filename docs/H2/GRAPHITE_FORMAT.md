# Haydee 2 Graphite Format

## Overview
Graphite is Haydee 2's replacement for Haydee 1's Director Graph system. It is a node-based visual scripting system stored within `.edith` map files. Unlike H1's director graph (which used `link { input X Toggle; output Y OnInteract; }` syntax), Graphite uses a flat field list with section markers.

## Location in .edith
Graphite data appears as `graph:` sections within the .edith file. Multiple graphs can exist in a single map.

## Graph Section Structure
```
graph: (null)          — section marker
x: int                 — graph editor canvas X offset
y: int                 — graph editor canvas Y offset
nodes: (null)          — node list section marker
links: (null)          — link list section marker
<node type names>      — ASCII strings defining node types
<node positions>       — x, y, index triplets for each node
<node values>          — valueA, valueB, property references
```

## Node Types Observed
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
- `OnLock` / `OnGeneric` / `OnTouch` — event triggers
- `Fade` — fade effect
- `Dialogue` / `DialogueNode` / `DialogueCaption` / `DialogueTopic` — dialogue system
- `Achieve` — achievement trigger
- `Activate` — activation
- `ShakeFX` — shake effect
- `LightTune` — light tuning
- `BackgroundFX` — background effects
- `Generic` — generic action
- `Branch` / `bLogic` / `bLocal` / `bWrite` / `bReady` — boolean logic
- `mString` / `sEqual` / `mItem` / `mClass` / `mFree` / `mGive` — string/item operations
- `pInvoker` — property invoker
- `Enable` — enable/disable

## Node Positions
Each node has:
```
x: int    — X position in graph editor
y: int    — Y position in graph editor
index: int — node index (0-based)
```

## Node Properties
Nodes can have properties like:
- `valueA`, `valueB` — values (int or float)
- `pLocate` — property location reference (ASCII string, e.g. "Interactive", "HandSoundR", "pLocate")
- `target` — target actor name (ASCII string)
- `sound` — sound file path (UTF-16LE)
- `event` — event name (ASCII string)
- `default` — default value (int/float)
- `priority` — priority value
- `looped` — loop flag (0/1)
- `overlap` — overlap flag
- `radius`, `magnitude`, `duration` — effect parameters
- `time` — time value
- `pin` — pin name (ASCII string)
- `outputEx` — output expression
- `sync` — sync flag (0/1)
- `bLocal`, `bWrite`, `bLogic`, `bReady` — boolean flags
- `color`, `colorMid`, `colorBack`, `colorEmi` — color values (int, -1 = default)
- `radius`, `magnitude`, `duration` — effect parameters

## Property References (pObj, pBool, etc.)
The user reports seeing `pObj` and `pBool` references. These are property references that link graph nodes to actor properties. In the parsed data, we see `pLocate` references to actor components like "Interactive", "HandSoundR", "pLocate".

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
- Multiple graphs can exist in a single map
- Graph positions (x, y) are editor canvas coordinates, not world coordinates
- The format is still being reverse-engineered; full node/link parsing is not yet complete
