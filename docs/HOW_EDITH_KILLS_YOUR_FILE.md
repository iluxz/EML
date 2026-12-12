# How Edith Kills Your File

A comprehensive guide to every known way Haydee's Edith editor can corrupt, destroy, or refuse to load your map.

Compiled from reverse engineering, EML documentation, and firsthand experience.

## 1. NaN Corruption (The Silent Killer)

**What happens:** Edith calculates vertex tangent/binormal vectors during save. If it encounters a degenerate triangle (zero-area face), the math produces `NaN` (Not a Number). Edith writes this as `-nan(ind)` into the file.

**What you see:** "Failed to load data" when reopening the map.

**Why it's bad:** The file was perfectly fine before the save. Edith corrupted its own output and can't read it back.

**Fix:** Search for `-nan(ind)` and replace with `0.0`.

**Prevention:** Avoid degenerate geometry (zero-area faces, duplicate vertices at same position).

## 2. CREATE_ALWAYS Truncation (The Data Wipe)

**What happens:** Edith uses `CreateFileA` with `CREATE_ALWAYS` flag when saving. This truncates the file to zero bytes IMMEDIATELY, before writing new data.

**What you see:** If Edith crashes during save (stack overflow, power loss, etc.), your file is now 0 bytes or partial.

**Why it's bad:** There is no atomic write. The old content is gone the instant save begins.

**Fix:** EML's `auto_backup.py` watches for changes and backs up before corruption.

**Prevention:** Always have backups. Use EML's safety tools.

## 3. Hyphens in Actor Names (The Crash)

**What happens:** If any actor name referenced from the director graph contains a hyphen (`Grate-2`), Edith crashes or refuses to load the map.

**What you see:** Edith closes unexpectedly or shows an error.

**Why it's bad:** The director graph parser doesn't handle hyphens in identifiers.

**Fix:** Rename actors to remove hyphens (`Grate2` instead of `Grate-2`).

**Prevention:** Only use `[A-Za-z][A-Za-z0-9_]*` for actor names.

## 4. Non-Letter First Character (The Refusal)

**What happens:** If an actor name starts with a number or special character, Edith may refuse to load the file entirely.

**What you see:** "Failed to load data" with no other error message.

**Why it's bad:** Edith's parser expects names to start with a letter.

**Fix:** Rename the actor to start with a letter.

**Prevention:** Always start actor names with a letter.

## 5. UTF-8 Encoding (The Wrong Charset)

**What happens:** If the file is saved as UTF-8 instead of UTF-16LE, Edith refuses to load it.

**What you see:** "Failed to load data" immediately.

**Why it's bad:** Edith expects UTF-16LE with BOM (`FF FE`). UTF-8 files have different byte patterns.

**Fix:** Re-save as UTF-16LE with BOM.

**Prevention:** Don't edit .edith files in text editors that default to UTF-8.

## 6. Unknown Director Node Classes (The Silent Failure)

**What happens:** If the director graph contains a node class that Edith doesn't recognize, it either silently ignores the node or refuses the entire map.

**What you see:** Either the node does nothing, or the map won't load.

**Why it's bad:** Haydee 1 registers exactly 34 node classes. Anything else is invalid.

**Fix:** Remove or replace unknown node classes with valid ones.

**Prevention:** Only use the 34 known classes. See EML's DIRECTOR_GRAPH.md.

## 7. Duplicate Node Indexes (The Broken Links)

**What happens:** If two director nodes share the same `index` value, links referencing that index become ambiguous and silently break.

**What you see:** Director graph appears to work but some connections don't fire.

**Why it's bad:** Links reference nodes by index, not by name. Duplicates cause silent misrouting.

**Fix:** Ensure all node indexes are unique within the map.

**Prevention:** Edith assigns indexes automatically. Don't hand-edit them.

## 8. Dangling Links (The Ghost References)

**What happens:** If you delete a node but don't remove its links, the links reference a non-existent node index.

**What you see:** Silent failure — the link does nothing.

**Why it's bad:** Edith doesn't clean up links when you delete nodes.

**Fix:** Manually remove links that reference deleted nodes.

**Prevention:** Delete nodes through Edith's UI, not by editing the file.

## 9. NavMesh Crashes (The Gameplay Killer)

**What happens:** NavMesh data can cause crashes during gameplay (not during editing).

**What you see:** Game crashes when entering the map, but Edith loads it fine.

**Why it's bad:** The corruption is in compiled .scene data, not the .edith source.

**Fix:** Remove NavMesh components from the map.

**Prevention:** Test maps in-game, not just in the editor.

## 10. Large Map Stack Overflow (The Memory Killer)

**What happens:** Edith crashes on very large maps due to a stack buffer overflow in haydee.dll.

**What you see:** Edith closes unexpectedly when opening or saving a large map.

**Why it's bad:** The stack overflow corrupts memory and can crash without warning.

**Fix:** Split large maps into smaller connected maps.

**Prevention:** Keep individual maps under ~3MB. Use Travel components to connect multiple maps.

## 11. Missing Semicolons (The Parser Confusion)

**What happens:** Property lines missing their trailing semicolon can cause parsing to bleed into the next line.

**What you see:** "Failed to load data" or garbled properties.

**Why it's bad:** Edith's parser uses semicolons as terminators. Missing one causes cascading parse errors.

**Fix:** Ensure every property line ends with `;`.

**Prevention:** Always save through Edith, not hand-edit.

## 12. Component Name Collisions (The Ambiguity)

**What happens:** Two components in the SAME actor share the same name.

**What you see:** Unpredictable behavior — enabling/disabling one affects the other.

**Why it's bad:** Components are addressed by name within their parent actor.

**Fix:** Ensure component names are unique within each actor.

**Prevention:** Edith auto-names components. Don't rename them manually.

## Summary

| # | Issue | Severity | Detectable? |
|---|-------|----------|-------------|
| 1 | NaN corruption | Critical | Yes (search for `-nan`) |
| 2 | CREATE_ALWAYS truncation | Critical | Yes (file size = 0) |
| 3 | Hyphens in names | High | Yes (search for `-` in names) |
| 4 | Non-letter first char | High | Yes (check first char) |
| 5 | UTF-8 encoding | High | Yes (check BOM) |
| 6 | Unknown node classes | Medium | Yes (compare against list) |
| 7 | Duplicate node indexes | Medium | Yes (count indexes) |
| 8 | Dangling links | Low | Yes (check references) |
| 9 | NavMesh crashes | Medium | Only in-game |
| 10 | Stack overflow | Medium | Only on large maps |
| 11 | Missing semicolons | Medium | Yes (check line endings) |
| 12 | Component collisions | Low | Yes (check within actor) |

## The Irony

Edith is the tool that creates the files it then refuses to load. Every corruption issue above was introduced BY Edith's own save process, not by the user.

The format is UTF-16LE text — literally JSON with extra steps. It could have been robust. It chose not to be.
