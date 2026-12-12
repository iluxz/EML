# Edith 2

A patched version of Haydee's Edith editor engine with critical bug fixes.

## Background

Haydee (2019) is a Russian puzzle-horror game by a small team. Its level editor, **Edith**, has 11 known bugs that can corrupt files, crash the editor, or cause data loss.

**Edith 2** reconstructs the engine source from reverse engineering and fixes these bugs.

## Architecture

```
edith.exe (1.8MB)     = UI shell (HDUI* classes, menus, dialogs, viewport)
haydee.dll  (3.5MB)   = engine (rendering, physics, audio, file I/O, BSP)
```

Most critical bugs live in **haydee.dll** (the engine), not the editor UI.

## The 11 Bugs

| # | Bug | Severity | Status |
|---|-----|----------|--------|
| 1 | `CREATE_ALWAYS` truncates file before write | 🔴 CRITICAL | ✅ Fixed |
| 2 | NaN corruption from degenerate triangles | 🔴 CRITICAL | ✅ Fixed |
| 3 | No auto-backup before save | 🔴 CRITICAL | ✅ Fixed |
| 4 | Hyphens in actor names crash parser | 🟡 HIGH | ✅ Fixed |
| 5 | UTF-8 files rejected | 🟡 HIGH | ✅ Fixed |
| 6 | CSGFill makes CSG invisible | 🟡 HIGH | ⏳ Planned |
| 7 | T-junction fix creates NaN | 🟡 HIGH | ✅ Fixed |
| 8 | Duplicate node indexes break links | 🟠 MEDIUM | ✅ Fixed |
| 9 | Deleting nodes leaves dangling links | 🟢 LOW | ✅ Fixed |
| 10 | Stack overflow on large maps | 🟠 MEDIUM | ⏳ Planned |
| 11 | CSG texture stretch on rotation | 🟠 MEDIUM | ⏳ Planned |

## Files

```
include/
  edith2.h                  - Master header
  edith2_fileio.h           - Atomic file writes, auto-backup, encoding detection
  edith2_nan_fix.h          - NaN sanitization, degenerate triangle detection
  edith2_tjunction_fix.h    - Safe T-junction resolution
  edith2_name_validation.h  - Actor name validation and auto-fix
  edith2_director_fix.h     - Director graph index/link fixes
```

## Key Fixes

### Atomic File Writes (Bug #1)
**Before:** `CreateFileA(path, CREATE_ALWAYS)` → file truncated to 0 bytes → write → crash = data lost

**After:** Write to `.tmp` → verify → backup `.bak` → atomic rename

### NaN Prevention (Bug #2, #7)
**Before:** Degenerate triangles → NaN tangent/binormal → written to file → "Failed to load data"

**After:** Detect degenerate triangles → skip or use defaults → validate before save

### Name Validation (Bug #4)
**Before:** `Actor My-Name` → crash on load

**After:** Validate `[A-Za-z][A-Za-z0-9_]*` → auto-sanitize → report issues

## Features

### Confirmation Dialogs
Instead of silently auto-fixing, Edith 2 asks first:

```
┌─────────────────────────────────────────┐
│  Save Validation                        │
│                                         │
│  Found 2 issue(s):                      │
│                                         │
│    - Actor 'Grate-2' contains hyphen    │
│    - NaN values in vertex data          │
│                                         │
│  Fix these issues?                      │
│                                         │
│         [Yes]    [No]    [Cancel]       │
└─────────────────────────────────────────┘
```

- **Yes** = apply fixes and save
- **No** = save anyway (user accepts risk)
- **Cancel** = abort save

### Director Graph Node Descriptions
Every node class has a description shown in the editor:

| Node | Category | Description |
|------|----------|-------------|
| `Startup` | Flow Control | Fires once when the map loads |
| `Once` | Flow Control | Passes through only the first time |
| `Delay` | Flow Control | Waits random time between min/max |
| `ReadBool` | Boolean | Reads a boolean, fires True/False |
| `WriteBool` | Boolean | Writes a boolean variable |
| `Enable` | Object | Enables/disables a target object |
| `Trigger` | Trigger | Fires when trigger volume is touched |
| `Play` | Audio | Plays a sound |
| `Travel` | Travel | Teleports player to another scene |
| `Finish` | Progress | Marks puzzle as complete |
| `Random2` | Condition | 50/50 random chance |

... and 23 more node types with full descriptions.

## Legal

This project involves reverse engineering a game the author owns (purchased on Steam). The RE work is for interoperability and bug fixing of the author's own modding tools. No game assets or code are redistributed.

## Credits

- **Haydee** by the Haydee team (original engine)
- **EML** - Haydee modding documentation
- **Edith 2** - bug fixes and reconstruction
