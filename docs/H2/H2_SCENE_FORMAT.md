# Haydee 2 .scene Format

## Overview
Haydee 2 `.scene` files use the `HD_CHUNK` container format. They contain the full scene graph with actors, components, transforms, and properties. File sizes range from 2MB+.

## Top-Level Structure
```
scene: "SceneName"     — scene name (ASCII string)
actors: (null)         — actors section marker
director: (null)       — director section (often empty)
Actor: (null)          — actor marker (repeated N times, N = number of actors)
Actor: (null)
...
<actor data blocks follow>
```

## Actor Markers
Before the actor data, there are N `Actor: (null)` markers (one per actor). These are just count/index markers — the actual actor data follows after the last marker.

## Actor Structure
Each actor starts when a `name` field is immediately followed by a `local` field.

```
name: "FloorEnd012"    — actor name (ASCII)
local: [16 floats]     — local transform matrix (4x4)
enabled: 0/1           — enabled flag
serial: int            — serial number
locked: 0/1            — locked flag
active: 0/1            — active flag
components: (null)     — components section marker
  <ComponentType>: (null)  — component marker
  name: "StaticUnion012"   — component name
  enabled: 0/1
  serial: int
  mesh: "Actors\...\FloorEnd.union"  — mesh file path (UTF-16LE)
  units: (null)        — units section
  group: int
  mask: int
  occlude: 0/1
  caching: 0/1
  FloorMatA: (null)    — material reference (no name)
  FloorMatB: (null)    — material reference
  material: "Textures\...\Mat.mtl" — material file path (UTF-16LE)
  colorR/G/B/E: int    — color values (-1 = default)
  <NextComponentType>: (null)
  ...
name: "FrameMain015"   — next actor
...
```

## Component Types Observed (N7_SEC_Shuttle.scene)
| Type | Count | Description |
|------|-------|-------------|
| StaticMesh | 107 | Static mesh component |
| Heap | 63 | Heap component |
| Compound | 45 | Physics compound body |
| StaticUnion | 23 | Combined mesh (union) |
| MaterialA/B/C/D | 19/18/6/1 | Material references |
| Collision | 16 | Collision component |
| SkinMesh | 16 | Skinned mesh |
| DialogueTopic | 13 | Dialogue topic |
| Delay | 12 | Delay node |
| DialogueCaption | 10 | Dialogue caption |
| DialogueNode | 10 | Dialogue node |
| Skeleton | 8 | Skeleton component |
| Ragdoll | 8 | Ragdoll physics |
| Branch | 7 | Conditional branch |
| Generic | 7 | Generic action |
| FloorMatA/B | 4/4 | Floor material references |
| Rotate | 4 | Rotation component |
| SoundFX | 4 | Sound effects |
| Enable | 4 | Enable/disable |
| OnWarp | 4 | Warp event |
| Interactive | 3 | Interactive component |
| PointLight | 3 | Point light |
| View | 3 | View/camera |
| Sound | 3 | Sound component |
| Fade | 3 | Fade effect |
| Dialogue | 3 | Dialogue system |
| Decal | 2 | Decal |
| OnInteract | 2 | Interaction event |
| OnLock | 2 | Lock event |
| Input | 2 | Input handling |
| ShakeFX | 2 | Shake effect |
| Activate | 2 | Activation |
| OnGeneric | 2 | Generic event |
| Reflection | 1 | Reflection probe |
| MaterialD | 1 | Material reference |
| Lock | 1 | Lock component |
| OnScene | 1 | Scene event |
| Speaker | 1 | Speaker component |
| Area | 1 | Area marker |
| Tremor | 1 | Tremor effect |
| GI | 1 | Global illumination |
| Director | 1 | Director/graphite component |
| Noname | 1 | Unnamed component |
| OnTouch | 1 | Touch event |
| LightTune | 1 | Light tuning |
| GameFinish | 1 | Game finish |
| BackgroundFX | 1 | Background effects |
| Achieve | 1 | Achievement trigger |
| ScreenCall | 1 | Screen management |
| ScreenClose | 1 | Screen management |

## Component Properties
Components have these common properties:
- `name`: component name (ASCII string)
- `enabled`: 0/1
- `serial`: int
- `hidden`: 0/1
- `expanded`: 0/1
- `selected`: 0/1
- `editorOnly`: 0/1
- `local`: [16 floats] (4x4 matrix)
- `global`: [16 floats] (4x4 matrix) — for StaticMesh
- `freeze`: [16 floats] (4x4 matrix)
- `mesh`: mesh file path (UTF-16LE)
- `material`: material file path (UTF-16LE)
- `collision`: collision file path (UTF-16LE)
- `skin`: skin file path (UTF-16LE)
- `skeleton`: skeleton reference
- `units`: units section marker
- `group`: int
- `mask`: int
- `occlude`: 0/1
- `caching`: 0/1
- `color`/`colorMid`/`colorBack`/`colorEmi`: int (-1 = default)
- `bounds`: bounding box (6 floats)
- `numVerts`/`numInds`: vertex/index counts
- `verts`/`inds`: vertex/index data
- `surface`: surface type
- `target`: target name (ASCII)
- `priority`: int
- `looped`: 0/1
- `overlap`: float
- `radius`/`magnitude`/`duration`: float
- `time`: float
- `default`: int/float
- `event`: event name (ASCII)
- `sync`: 0/1
- `pin`: pin name (ASCII)
- `value`/`valueA`/`valueB`: values
- `sound`: sound file path (UTF-16LE)
- `widget`: widget file path (UTF-16LE)
- `filename`: filename
- `embedded`/`persistent`: flags
- `x`/`y`: coordinates
- `index`: index value
- `units`: units
- `maps`/`images`: image references
- `info`/`mInfo`: info data
- `props`: properties
- `controls`/`keyboard`/`mouse`/`gamepad`: input settings
- `sKeyClass`/`sProperty`/`sScene`/`sTarget`/`sEntry`: string references
- `rDefault`/`rEmergency`/`rMaterial`/`rSelect`/`rSound`/`rZero`: references
- `pgroup`/`pmask`/`rgroup`/`rmask`: group/mask values
- `pGame`/`pPlayer`/`pScreen`/`pService`/`pThis`: pointer references
- `pLocate`: locate reference
- `outputEx`: output expression
- `bConsume`/`bLocal`/`bLocked`/`bProperty`/`bWrite`: boolean flags
- `mConsume`/`mInfo`/`mItem`: misc values
- `cConstant`/`cSelect`: constants
- `fLess`/`fProperty`: float values
- `iOne`: integer value
- `shape`/`shapes`/`numShapes`: shape data
- `transforms`/`numTransforms`: transform data
- `pose`: pose data
- `source`: source reference
- `state`: state value
- `step`: step value
- `drop`: drop value
- `freeze`: freeze flag
- `hidden`: hidden flag
- `expanded`: expanded flag
- `selected`: selected flag
- `start`: start value
- `surface`: surface type
- `target`: target name
- `priority`: priority value
- `looped`: loop flag
- `overlap`: overlap flag
- `radius`/`magnitude`/`duration`: effect parameters
- `time`: time value
- `default`: default value
- `value`/`valueA`/`valueB`: values
- `event`: event name
- `sync`: sync flag
- `pin`: pin name
- `sound`: sound file path
- `widget`: widget file path
- `filename`: filename
- `embedded`/`persistent`: flags
- `x`/`y`: coordinates
- `index`: index value
- `units`: units
- `maps`/`images`: image references
- `info`/`mInfo`: info data
- `props`: properties
- `controls`/`keyboard`/`mouse`/`gamepad`: input settings

## Verified Stats (N7_SEC_Shuttle.scene)
- Total fields: 7458
- Actor markers: 199
- Actors parsed: 199
- Total components: 477
- Unique field names: 216
- File size: 2.2 MB
