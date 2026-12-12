// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Master Header
// Reconstructed from haydee.dll RE
//
// This is the main include for the entire engine.
// It ties together all subsystems:
//   - Core types (math, strings)
//   - Data serialization (HDData)
//   - File I/O (atomic writes, auto-backup)
//   - Mesh loading (.mesh HD_CHUNK format)
//   - Collision (.compound HD_COMPOUND format)
//   - Materials (.mtl HD_DATA_TXT format)
//   - BSP/CSG (Build Solid pipeline)
//   - Director graph (visual scripting)
//   - Scene system (.scene HD_CHUNK format)
//
// Known bugs fixed from original:
//   1. CREATE_ALWAYS truncation -> atomic write
//   2. NaN corruption -> sanitization
//   3. No auto-backup -> auto-backup
//   4. Hyphen crash -> name validation
//   5. UTF-8 refusal -> auto-detect encoding
//   7. T-junction NaN -> skip degenerate triangles
//   8. Duplicate indexes -> auto-fix
//   9. Dangling links -> auto-cleanup
// ═══════════════════════════════════════════════════════════════

#pragma once

// Core types (math, strings, colors)
#include "hd_types.h"

// Data serialization (HD_DATA_TXT format)
#include "hd_data.h"

// File I/O (with atomic write fix)
#include "hd_fileio.h"

// Mesh system (.mesh HD_CHUNK format)
#include "hd_mesh.h"

// Collision system (.compound HD_COMPOUND format)
#include "hd_compound.h"

// Material system (.mtl format)
#include "hd_material.h"

// BSP/CSG (Build Solid pipeline)
#include "hd_bsp.h"

// Director graph (visual scripting)
#include "hd_director.h"

// Scene system (.scene HD_CHUNK format)
#include "hd_scene.h"

// ═══════════════════════════════════════════════════════════════
// Engine version info
// ═══════════════════════════════════════════════════════════════

#define HAYDEE_ENGINE_VERSION "2.0.0-edith2"
#define HAYDEE_ENGINE_BUILD   __DATE__ " " __TIME__

// ═══════════════════════════════════════════════════════════════
// Quick start
// ═══════════════════════════════════════════════════════════════
//
// #include "hd_engine.h"
//
// // Load a scene
// HDScene scene;
// scene.LoadFromFile(L"Maps\\MyMap.scene");
//
// // Or load from .edith
// scene.LoadFromEdith(L"Maps\\MyMap.edith");
//
// // Access actors
// for (auto& actor : scene.actors) {
//     printf("Actor: %s (%s)\n", actor.name.c_str(), actor.type.c_str());
// }
//
// // Load a mesh
// HDMesh mesh;
// mesh.LoadFromFile(L"Props\\Pipes\\Pipe16x32.mesh");
//
// // Load collision
// HDCompound compound;
// compound.LoadFromFile(L"Props\\Pipes\\Pipe16x32.compound");
//
// // Load material
// HDEMaterial material;
// material.Load(L"Props\\Pipes\\Pipe.mtl");
//
// // Build Solid
// std::vector<CSGBrush> brushes = { ... };
// CSGSolid solid;
// solid.Build(brushes, [](const char* msg) { printf("%s\n", msg); });
//
// ═══════════════════════════════════════════════════════════════
