# Haydee 2 .scene Format

## Overview
Haydee 2 `.scene` files use the `HD_CHUNK` container format. They contain the full scene graph with actors, components, transforms, and properties. File sizes range from ~2MB+.

## Top-Level Structure
```
scene: (null)          — type marker
actors: (null)         — actors section marker
Actor: (null)          — actor entry (repeated)
Actor: (null)
...
```

## Component Types (216 unique field names)
The following are component type markers (appear as field names with type=0/null):

### Geometry
- `StaticMesh` — static mesh component
- `StaticUnion` — static union (combined meshes)
- `Collision` — collision component
- `Compound` — compound (physics body)
- `MeshTune` — mesh tuning

### Rendering
- `Sprite` — sprite component
- `Decal` — decal
- `Reflection` — reflection probe
- `GI` — global illumination
- `PointLight` — point light
- `Ragdoll` — ragdoll physics
- `SkinMesh` — skinned mesh
- `Skeleton` — skeleton component

### Interaction
- `Interactive` — interactive component
- `Lock` — lock component
- `Entry` — entry point
- `Socket` — socket attachment
- `Sound` — sound component
- `Speaker` — speaker component
- `Activate` — activation trigger
- `Enable` — enable/disable

### Logic/Scripting
- `Director` — director/graphite component
- `OnInteract` — interaction event
- `OnTouch` — touch event
- `OnWarp` — warp event
- `OnGeneric` — generic event
- `OnScene` — scene event
- `OnLock` — lock event
- `Delay` — delay node
- `Branch` — conditional branch
- `Enable` — enable/disable
- `Fade` — fade effect
- `Generic` — generic action
- `Play` — play action
- `View` — view control
- `Warp` — warp action
- `Rotate` — rotation
- `ShakeFX` — shake effect
- `LightTune` — light tuning
- `BackgroundFX` — background effects
- `Tremor` — tremor effect
- `Activate` — activation
- `Input` — input handling
- `ScreenCall` / `ScreenClose` — screen management
- `Dialogue` / `DialogueNode` / `DialogueCaption` / `DialogueTopic` — dialogue system
- `Achieve` — achievement trigger
- `GameFinish` — game finish
- `SoundFX` / `SpeakerPlay` — sound playback
- `OverrideSequence` — sequence override
- `Heap` — heap management
- `Lock` — lock

### Other
- `Area` — area marker
- `Entry` — entry point
- `Form` — form component
- `Heap` — heap
- `Noname` — unnamed component
- `Shape` — shape
- `Sensor` — sensor

## Common Properties
- `name` — component/actor name (ASCII string)
- `local` — local transform (16 floats, 4x4 matrix)
- `global` — global transform (16 floats, 4x4 matrix)
- `enabled` — enabled flag (0/1)
- `serial` — serial number (int)
- `locked` — locked flag (0/1)
- `active` — active flag (0/1)
- `components` — components section marker
- `mesh` — mesh file path (UTF-16LE)
- `material` — material file path (UTF-16LE)
- `group` — group ID (int)
- `mask` — mask (int)
- `occlude` — occlude flag (0/1)
- `caching` — caching flag (0/1)
- `color` / `colorR` / `colorG` / `colorB` / `colorE` / `colorMid` / `colorBack` / `colorEmi` — color values (int, -1 = default)
- `bounds` — bounding box (6 floats)
- `numVerts` / `numInds` — vertex/index counts
- `verts` / `inds` — vertex/index data
- `collision` — collision file path (UTF-16LE)
- `skin` — skin file path (UTF-16LE)
- `skeleton` — skeleton reference
- `surface` — surface type
- `target` — target actor name (ASCII)
- `priority` — priority value (int)
- `looped` — loop flag (0/1)
- `overlap` — overlap flag
- `radius` / `magnitude` / `duration` — effect parameters (float)
- `time` — time value (float)
- `default` — default value (int/float)
- `event` — event name (ASCII)
- `sync` — sync flag (0/1)
- `pin` — pin name (ASCII)
- `value` / `valueA` / `valueB` — values
- `target` — target name
- `sound` — sound file path (UTF-16LE)
- `widget` — widget file path (UTF-16LE)
- `filename` — filename (UTF-16LE or type=6 raw)
- `embedded` / `persistent` — flags
- `x` / `y` — coordinates
- `index` — index value
- `enabled` / `editorOnly` — flags
- `hidden` — hidden flag
- `expanded` — expanded flag
- `selected` — selected flag
- `locked` — locked flag
- `start` / `state` — state values
- `speed` — speed value
- `mass` / `density` — physics properties
- `ccd` — continuous collision detection
- `angularExp` / `linearExp` — expansion values
- `flow` — flow value
- `channel` — channel
- `layer` — layer
- `distance` — distance value
- `fov` / `znear` / `zfar` — camera properties
- `resolution` — resolution
- `intensity` — intensity
- `boost` / `mediaBoost` — boost values
- `giStrength` / `globalReflect` — GI properties
- `cellSize` / `iterations` — grid properties
- `size` — size value
- `count` — count value
- `units` — units
- `maps` / `images` — image references
- `info` / `mInfo` — info data
- `props` — properties
- `controls` / `keyboard` / `mouse` / `gamepad` — input settings
- `sKeyClass` / `sProperty` / `sScene` / `sTarget` / `sEntry` — string references
- `rDefault` / `rEmergency` / `rMaterial` / `rSelect` / `rSound` / `rZero` — references
- `pgroup` / `pmask` / `rgroup` / `rmask` — group/mask values
- `pGame` / `pPlayer` / `pScreen` / `pService` / `pThis` — pointer references
- `pLocate` — locate reference
- `outputEx` — output expression
- `bConsume` / `bLocal` / `bLocked` / `bProperty` / `bWrite` — boolean flags
- `mConsume` / `mInfo` / `mItem` — misc values
- `cConstant` / `cSelect` — constants
- `fLess` / `fProperty` — float values
- `iOne` — integer value
- `shape` / `shapes` / `numShapes` — shape data
- `transforms` / `numTransforms` — transform data
- `pose` — pose data
- `source` — source reference
- `state` — state value
- `step` — step value
- `drop` — drop value
- `freeze` — freeze flag
- `hidden` — hidden flag
- `expanded` — expanded flag
- `selected` — selected flag
- `start` — start value
- `surface` — surface type
- `target` — target name
- `priority` — priority value
- `looped` — loop flag
- `overlap` — overlap flag
- `radius` / `magnitude` / `duration` — effect parameters
- `time` — time value
- `default` — default value
- `value` / `valueA` / `valueB` — values
- `event` — event name
- `sync` — sync flag
- `pin` — pin name
- `outputEx` — output expression
- `bLocal` / `bWrite` / `bLogic` / `bReady` — boolean flags
- `color` / `colorMid` / `colorBack` / `colorEmi` — color values
- `bounds` — bounding box
- `numVerts` / `numInds` — vertex/index counts
- `verts` / `inds` — vertex/index data
- `collision` — collision file path
- `skin` — skin file path
- `skeleton` — skeleton reference
- `surface` — surface type
- `target` — target name
- `priority` — priority value
- `looped` — loop flag
- `overlap` — overlap flag
- `radius` / `magnitude` / `duration` — effect parameters
- `time` — time value
- `default` — default value
- `event` — event name
- `sync` — sync flag
- `pin` — pin name
- `value` / `valueA` / `valueB` — values
- `target` — target name
- `sound` — sound file path
- `widget` — widget file path
- `filename` — filename
- `embedded` / `persistent` — flags
- `x` / `y` — coordinates
- `index` — index value
- `units` — units

## Notes
- The .scene format uses a flat field list with section markers (Actor, StaticMesh, Collision, etc.)
- Each section marker is followed by its properties until the next marker
- Actor entries contain nested component sections
- The format is similar to H1's .scene (which was also binary HD_CHUNK)
- File sizes: 2MB+ for complex scenes
- The N7_SEC_Shuttle.scene has 7458 fields and 216 unique field names
