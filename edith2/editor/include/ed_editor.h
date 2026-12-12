// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Master Header
// Reconstructed from edith.exe RE
//
// This is the main include for the entire editor.
// Must look and behave identically to original Edith.
//
// Architecture:
//   ed_ui.h        - UI framework (controls, widgets, painting)
//   ed_dialog.h    - Dialog system (message, confirm, file browsers)
//   ed_menu.h      - Menu system (popup menus, items, submenus)
//   ed_viewport.h  - 3D viewport (camera, orbit/pan/zoom)
//   ed_core.h      - Editor core (modes, tools, objects, history)
//
// Engine (from hd_engine.h):
//   hd_types.h     - Core math types
//   hd_data.h      - Data serialization
//   hd_fileio.h    - File I/O (atomic writes)
//   hd_mesh.h      - Mesh loading
//   hd_compound.h  - Collision loading
//   hd_material.h  - Material loading
//   hd_bsp.h       - BSP/CSG Build Solid
//   hd_director.h  - Director graph
//   hd_scene.h     - Scene loading
// ═══════════════════════════════════════════════════════════════

#pragma once

// ── Engine ──
#include "../../engine/include/hd_engine.h"

// ── Editor ──
#include "ed_ui.h"
#include "ed_dialog.h"
#include "ed_menu.h"
#include "ed_viewport.h"
#include "ed_core.h"

// ═══════════════════════════════════════════════════════════════
// Editor version info
// ═══════════════════════════════════════════════════════════════

#define EDITH2_VERSION "2.0.0"
#define EDITH2_BUILD   __DATE__ " " __TIME__

// ═══════════════════════════════════════════════════════════════
// Quick start
// ═══════════════════════════════════════════════════════════════
//
// #include "ed_editor.h"
//
// int main() {
//     // Initialize
//     HDESetup::Initialize();
//
//     // Create viewport
//     HDEView view;
//     hdEViewBind(&view);
//
//     // Load scene
//     HDScene scene;
//     scene.LoadFromFile(L"Maps\\MyMap.scene");
//
//     // Main loop
//     while (running) {
//         // Handle input
//         // Update
//         // Render
//         view.OnPaint();
//     }
//
//     HDESetup::Shutdown();
//     return 0;
// }
//
// ═══════════════════════════════════════════════════════════════
