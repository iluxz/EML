// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Viewport System
// Reconstructed from edith.exe RE
//
// 3D viewport with orbit/pan/zoom camera controls.
// Must look identical to original Edith viewport.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "ed_ui.h"
#include "hd_types.h"
#include <vector>
#include <functional>

// ═══════════════════════════════════════════════════════════════
// Camera state
// ═══════════════════════════════════════════════════════════════

struct HDCamera {
    HDFloat3 position = {0, 5, -10};
    HDFloat3 target = {0, 0, 0};
    HDFloat3 up = {0, 1, 0};
    float fov = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

    // Orbit parameters
    float orbitTheta = 0.0f;   // horizontal angle
    float orbitPhi = 0.3f;     // vertical angle
    float orbitDistance = 10.0f;

    void UpdateOrbit() {
        position.x = target.x + orbitDistance * cosf(orbitPhi) * sinf(orbitTheta);
        position.y = target.y + orbitDistance * sinf(orbitPhi);
        position.z = target.z + orbitDistance * cosf(orbitPhi) * cosf(orbitTheta);
    }

    HDMat4 GetViewMatrix() const {
        return HDMat4::MakeLookAt(position, target, up);
    }

    HDMat4 GetProjectionMatrix(float aspect) const {
        return HDMat4::MakePerspective(fov, aspect, nearPlane, farPlane);
    }
};

// ═══════════════════════════════════════════════════════════════
// Viewport state history (for undo/redo of camera moves)
// ═══════════════════════════════════════════════════════════════

struct HDViewportState {
    HDCamera camera;
    int scrollOffset = 0;
};

// ═══════════════════════════════════════════════════════════════
// HDUIViewport - 3D viewport widget
// ═══════════════════════════════════════════════════════════════

class HDUIViewport : public HDUIControl {
public:
    HDCamera camera;
    std::vector<HDViewportState> undoStack;
    std::vector<HDViewportState> redoStack;
    int maxUndoStates = 50;

    // Interaction state
    bool orbiting = false;
    bool panning = false;
    bool zooming = false;
    bool freeLook = false;
    int lastMouseX = 0, lastMouseY = 0;
    int scrollOffset = 0;

    // Tool interaction
    bool toolActive = false;
    int toolBeginX = 0, toolBeginY = 0;
    int toolMoveX = 0, toolMoveY = 0;

    // Callbacks
    HDOnVoid onRender;
    HDOnVoid onCommitViewport;
    HDOnVoid onToolBegin;
    HDOnVoid onToolEnd;
    std::function<void(int, int)> onToolMove;
    std::function<void(int, int)> onToolScan;

    HDUIViewport(HDUIWidget* parent = nullptr) {
        SetSize(800, 600);
        camera.UpdateOrbit();
    }

    // ═══════════════════════════════════════════════════════════
    // Camera controls
    // ═══════════════════════════════════════════════════════════

    void OnOrbitBegin() {
        PushUndo();
        orbiting = true;
    }

    void OnOrbit(int dx, int dy) {
        camera.orbitTheta -= dx * 0.01f;
        camera.orbitPhi -= dy * 0.01f;
        camera.orbitPhi = (std::max)(-1.5f, (std::min)(1.5f, camera.orbitPhi));
        camera.UpdateOrbit();
    }

    void OnOrbitEnd() {
        orbiting = false;
        if (onCommitViewport) onCommitViewport();
    }

    void OnPanBegin() {
        PushUndo();
        panning = true;
    }

    void OnPan(int dx, int dy) {
        float scale = camera.orbitDistance * 0.002f;
        HDFloat3 right = camera.GetViewMatrix().TransformDirection({1, 0, 0});
        HDFloat3 up = camera.GetViewMatrix().TransformDirection({0, 1, 0});
        camera.target = camera.target + right * (-dx * scale) + up * (dy * scale);
        camera.UpdateOrbit();
    }

    void OnPanEnd() {
        panning = false;
        if (onCommitViewport) onCommitViewport();
    }

    void OnZoomBegin() {
        PushUndo();
        zooming = true;
    }

    void OnZoom(int dx, int dy) {
        camera.orbitDistance *= (1.0f + dy * 0.001f);
        camera.orbitDistance = (std::max)(0.5f, (std::min)(1000.0f, camera.orbitDistance));
        camera.UpdateOrbit();
    }

    void OnZoomEnd() {
        zooming = false;
        if (onCommitViewport) onCommitViewport();
    }

    void OnFreeBegin() {
        PushUndo();
        freeLook = true;
    }

    void OnFreeEnd() {
        freeLook = false;
    }

    void OnScroll(int delta) {
        scrollOffset += delta * 30;
    }

    void OnSeek(float theta, float phi) {
        camera.orbitTheta = theta;
        camera.orbitPhi = phi;
        camera.UpdateOrbit();
    }

    // ═══════════════════════════════════════════════════════════
    // Mouse handling
    // ═══════════════════════════════════════════════════════════

    void OnCursorDown(int button, int px, int py) override {
        lastMouseX = px;
        lastMouseY = py;

        if (button == HD_MOUSE_LEFT) {
            // Check if tool is active
            if (toolActive) {
                toolBeginX = px;
                toolBeginY = py;
                if (onToolBegin) onToolBegin();
            } else {
                OnOrbitBegin();
            }
        } else if (button == HD_MOUSE_RIGHT) {
            OnPanBegin();
        } else if (button == HD_MOUSE_MIDDLE) {
            OnZoomBegin();
        }
    }

    void OnCursorUp(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT) {
            if (toolActive) {
                if (onToolEnd) onToolEnd();
            } else {
                OnOrbitEnd();
            }
        } else if (button == HD_MOUSE_RIGHT) {
            OnPanEnd();
        } else if (button == HD_MOUSE_MIDDLE) {
            OnZoomEnd();
        }
    }

    void OnCursorMove(int px, int py) override {
        int dx = px - lastMouseX;
        int dy = py - lastMouseY;
        lastMouseX = px;
        lastMouseY = py;

        if (toolActive) {
            toolMoveX = px;
            toolMoveY = py;
            if (onToolMove) onToolMove(dx, dy);
        } else if (orbiting) {
            OnOrbit(dx, dy);
        } else if (panning) {
            OnPan(dx, dy);
        } else if (zooming) {
            OnZoom(dx, dy);
        }
    }

    void OnCursorScroll(int px, int py, int delta) override {
        OnScroll(delta);
    }

    // ═══════════════════════════════════════════════════════════
    // Tool interaction
    // ═══════════════════════════════════════════════════════════

    void SetToolActive(bool active) {
        toolActive = active;
    }

    // ═══════════════════════════════════════════════════════════
    // Undo/Redo
    // ═══════════════════════════════════════════════════════════

    void PushUndo() {
        HDViewportState state;
        state.camera = camera;
        state.scrollOffset = scrollOffset;
        undoStack.push_back(state);
        if ((int)undoStack.size() > maxUndoStates) {
            undoStack.erase(undoStack.begin());
        }
        redoStack.clear();
    }

    void UndoState() {
        if (undoStack.empty()) return;
        HDViewportState current;
        current.camera = camera;
        current.scrollOffset = scrollOffset;
        redoStack.push_back(current);

        camera = undoStack.back().camera;
        scrollOffset = undoStack.back().scrollOffset;
        undoStack.pop_back();
    }

    void RedoState() {
        if (redoStack.empty()) return;
        HDViewportState current;
        current.camera = camera;
        current.scrollOffset = scrollOffset;
        undoStack.push_back(current);

        camera = redoStack.back().camera;
        scrollOffset = redoStack.back().scrollOffset;
        redoStack.pop_back();
    }

    void ClearStateHistory() {
        undoStack.clear();
        redoStack.clear();
    }

    // ═══════════════════════════════════════════════════════════
    // View helpers
    // ═══════════════════════════════════════════════════════════

    HDFloat3 SelectionCenter() const {
        return camera.target;
    }

    bool HasSelection() const {
        return false; // Override in derived class
    }

    void ViewBounds(const HDBounds& bounds, int flags = 0) {
        camera.target = bounds.Center();
        HDFloat3 size = bounds.Size();
        float maxDim = (std::max)(size.x, (std::max)(size.y, size.z));
        camera.orbitDistance = maxDim * 2.0f + 1.0f;
        camera.UpdateOrbit();
    }

    void CommitMatrix() {
        if (onCommitViewport) onCommitViewport();
    }

    void StoreState() {
        PushUndo();
    }

    void RestoreState() {
        UndoState();
    }

    // ═══════════════════════════════════════════════════════════
    // Render
    // ═══════════════════════════════════════════════════════════

    void OnRender() {
        // This would set up OpenGL matrices and call scene render
        // For now, just call the callback
        if (onRender) onRender();
    }

    void OnPaint() override {
        // Viewport background
        HDUIPainter::FillRect(x, y, width, height, 0x1A1A2EFF);

        // Border
        HDUIPainter::WireRect(x, y, width, height, 0x444444FF);

        // Render 3D scene
        OnRender();
    }

    void OnSize(int w, int h) override {
        width = w;
        height = h;
    }

    void OnMessage(int msg, void* data) override {
        // Handle custom messages
    }
};

// ═══════════════════════════════════════════════════════════════
// HDEView - editor view (owns the viewport)
// ═══════════════════════════════════════════════════════════════

class HDEView {
public:
    HDUIViewport* viewport = nullptr;
    bool visible = true;

    HDEView() {
        viewport = new HDUIViewport();
    }

    ~HDEView() {
        delete viewport;
    }

    void OnPaint() {
        if (viewport && visible) viewport->OnPaint();
    }

    void OnTick(float dt) {
        // Update animations, etc.
    }

    void OnSize(int w, int h) {
        if (viewport) viewport->OnSize(w, h);
    }

    // Forward events to viewport
    void OnCursorDown(int b, int x, int y) { if (viewport) viewport->OnCursorDown(b, x, y); }
    void OnCursorUp(int b, int x, int y) { if (viewport) viewport->OnCursorUp(b, x, y); }
    void OnCursorMove(int x, int y) { if (viewport) viewport->OnCursorMove(x, y); }
    void OnCursorScroll(int x, int y, int d) { if (viewport) viewport->OnCursorScroll(x, y, d); }
};

// Global view instance
inline HDEView* hdEView() {
    static HDEView view;
    return &view;
}
