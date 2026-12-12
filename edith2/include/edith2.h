// ═══════════════════════════════════════════════════════════════
// Edith 2 - Engine Fixes
// A patched version of Haydee's engine with critical bug fixes
//
// Original: haydee.dll + edith.exe (Haydee, 2019)
// Fixes: 11 known bugs that corrupt files, crash the editor,
//        or cause data loss.
//
// Architecture:
//   edith.exe  = UI shell (HDUI* classes)
//   haydee.dll = engine (rendering, physics, audio, file I/O, BSP)
//
// This header provides drop-in replacements for the buggy functions.
// ═══════════════════════════════════════════════════════════════

#pragma once

// ── File I/O Fixes ──
// Bug #1: CREATE_ALWAYS truncates file to 0 bytes before write
// Bug #2: No auto-backup before save
// Bug #5: UTF-8 files rejected (expects UTF-16LE only)
#include "edith2_fileio.h"

// ── NaN Corruption Fix ──
// Bug #3: Degenerate triangles produce -nan(ind) in tangent/binormal
// Bug #7: T-junction fixing creates -nan(ind)
#include "edith2_nan_fix.h"
#include "edith2_tjunction_fix.h"

// ── Name Validation Fix ──
// Bug #4: Hyphens in actor names crash director graph parser
// Bug #5b: Non-letter first character causes load refusal
#include "edith2_name_validation.h"

// ── Director Graph Fixes ──
// Bug #8: Duplicate node indexes cause silent link breakage
// Bug #9: Deleting nodes doesn't clean up links (dangling references)
#include "edith2_director_fix.h"

// ── Confirmation Dialogs + Node Descriptions ──
// Feature: Ask before fixing instead of auto-fixing
// Feature: Description for each director graph node
#include "edith2_dialog.h"

// ═══════════════════════════════════════════════════════════════
// Quick fix summary
// ═══════════════════════════════════════════════════════════════
//
// | # | Bug                    | Severity  | Fix File              |
// |---|------------------------|-----------|-----------------------|
// | 1 | CREATE_ALWAYS          | CRITICAL  | edith2_fileio.h       |
// | 2 | NaN corruption         | CRITICAL  | edith2_nan_fix.h      |
// | 3 | No auto-backup         | CRITICAL  | edith2_fileio.h       |
// | 4 | Hyphen crash           | HIGH      | edith2_name_validation.h |
// | 5 | UTF-8 refusal          | HIGH      | edith2_fileio.h       |
// | 6 | CSGFill invisible      | HIGH      | (BSP - in progress)   |
// | 7 | T-junction NaN         | HIGH      | edith2_tjunction_fix.h|
// | 8 | Duplicate indexes      | MEDIUM    | edith2_director_fix.h |
// | 9 | Dangling links         | LOW       | edith2_director_fix.h |
// |10 | Stack overflow         | MEDIUM    | (memory - in progress)|
// |11 | CSG texture stretch    | MEDIUM    | (UV - in progress)    |
//
// ═══════════════════════════════════════════════════════════════
