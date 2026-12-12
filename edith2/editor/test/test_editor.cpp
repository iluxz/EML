// Edith 2 - Editor Test
// Verifies editor headers compile

#include "ed_editor.h"
#include <cstdio>
#include <cassert>

int main() {
    printf("=== Edith 2 Editor Test ===\n");
    printf("Version: %s\n", EDITH2_VERSION);
    printf("Build: %s\n\n", EDITH2_BUILD);

    // ── Test 1: UI Framework ──
    printf("[1] UI Framework... ");
    {
        HDFont font(12, "Arial");
        assert(font.GetHeight() == 12);
        assert(font.GetWidth("Hello") > 0);

        HDUIControl control;
        control.SetSize(100, 50);
        control.SetText("test");
        assert(control.width == 100);
        assert(control.text == "test");

        HDUIButton btn(nullptr, "Click", []() {});
        assert(btn.text == "Click");

        HDUIEdit edit(nullptr, &font);
        assert(edit.text.empty());

        printf("OK\n");
    }

    // ── Test 2: Dialog System ──
    printf("[2] Dialog System... ");
    {
        HDFont font(12, "Arial");
        HDUIMessageBox msgBox("Test", nullptr, &font);
        assert(msgBox.title == "Test");
        assert(!msgBox.visible);

        HDUIConfirmBox confirm("Confirm", nullptr, nullptr, nullptr, &font);
        assert(confirm.title == "Confirm");

        printf("OK\n");
    }

    // ── Test 3: Menu System ──
    printf("[3] Menu System... ");
    {
        HDFont font(12, "Arial");
        HDUIMenu menu(&font);
        assert(!menu.visible);

        auto* item = new HDUIMenuClick(&font, "Test Item", []() {});
        menu.AddChild(item);
        assert(menu.children.size() == 1);

        menu.ShowFrom(100, 100);
        assert(menu.visible);

        menu.Hide();
        assert(!menu.visible);

        printf("OK\n");
    }

    // ── Test 4: Viewport ──
    printf("[4] Viewport... ");
    {
        HDUIViewport viewport;
        assert(viewport.camera.orbitDistance > 0);

        // Test orbit
        viewport.OnOrbitBegin();
        viewport.OnOrbit(10, 10);
        viewport.OnOrbitEnd();

        // Test undo
        viewport.PushUndo();
        viewport.camera.orbitDistance = 20.0f;
        viewport.UndoState();
        assert(viewport.camera.orbitDistance != 20.0f);

        printf("OK\n");
    }

    // ── Test 5: Editor Core ──
    printf("[5] Editor Core... ");
    {
        HDEMode mode;
        assert(mode.selection.empty());

        HDEHistory history;
        history.Begin();
        history.End();
        assert(history.position == 0);

        HDEVarCounter counter("Test");
        assert(counter.Generate() == 0);
        assert(counter.Generate() == 1);

        printf("OK\n");
    }

    // ── Test 6: Camera ──
    printf("[6] Camera... ");
    {
        HDCamera cam;
        cam.UpdateOrbit();

        HDMat4 view = cam.GetViewMatrix();
        HDMat4 proj = cam.GetProjectionMatrix(16.0f / 9.0f);

        // Check matrices are valid (not all zeros)
        bool valid = false;
        for (int i = 0; i < 16; i++) {
            if (view.m[i] != 0 || proj.m[i] != 0) {
                valid = true;
                break;
            }
        }
        assert(valid);

        printf("OK\n");
    }

    // ── Test 7: Engine Integration ──
    printf("[7] Engine Integration... ");
    {
        // Verify engine types are accessible
        HDFloat3 v(1, 2, 3);
        HDMat4 m = HDMat4::MakeIdentity();
        HDQuat q = HDQuat::Identity();

        // Verify director graph
        DirectorGraph graph;
        auto* node = graph.AddNode("Startup");
        assert(node != nullptr);
        assert(IsValidNodeClass("Startup"));

        printf("OK\n");
    }

    // ── Test 8: Object System ──
    printf("[8] Object System... ");
    {
        HDEObject obj;
        obj.name = "TestObject";
        assert(obj.name == "TestObject");
        assert(!obj.selected);

        obj.OnSelect();
        // Selection handled by mode

        printf("OK\n");
    }

    printf("\n=== All editor tests passed! ===\n");
    return 0;
}
