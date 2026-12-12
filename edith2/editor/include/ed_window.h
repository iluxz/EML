// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Win32 Window System
// Reconstructed from edith.exe RE
//
// Creates the main editor window with menu bar and viewport.
// Must look identical to original Edith.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include <windows.h>
#include "ed_gl.h"
#include "ed_viewport.h"
#include "ed_menu.h"
#include "ed_dialog.h"
#include <string>
#include <functional>

// ═══════════════════════════════════════════════════════════════
// Window class name
// ═══════════════════════════════════════════════════════════════

#define EDITH2_WINDOW_CLASS "Edith2WindowClass"
#define EDITH2_WINDOW_TITLE "Edith"

// ═══════════════════════════════════════════════════════════════
// Window messages
// ═══════════════════════════════════════════════════════════════

#define ED_WM_RENDER      (WM_USER + 1)
#define ED_WM_TICK        (WM_USER + 2)
#define ED_WM_RESIZE      (WM_USER + 3)

// ═══════════════════════════════════════════════════════════════
// HDUIWidgetSize - window size persistence
// ═══════════════════════════════════════════════════════════════

struct HDUIWidgetSize {
    int x = 100, y = 100;
    int width = 1280, height = 800;
    bool maximized = false;

    void Save(const std::string& name) {
        // Would save to config
    }

    void Load(const std::string& name) {
        // Would load from config
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIWidgetRecent - recent files tracking
// ═══════════════════════════════════════════════════════════════

struct HDUIWidgetRecent {
    std::vector<std::string> files;
    int maxRecords = 20;

    void Add(const std::string& path) {
        auto it = std::find(files.begin(), files.end(), path);
        if (it != files.end()) files.erase(it);
        files.insert(files.begin(), path);
        if ((int)files.size() > maxRecords) files.resize(maxRecords);
    }

    void Remove(const std::string& path) {
        auto it = std::find(files.begin(), files.end(), path);
        if (it != files.end()) files.erase(it);
    }

    void Clear() { files.clear(); }
};

// ═══════════════════════════════════════════════════════════════
// EdithWindow - main editor window
// ═══════════════════════════════════════════════════════════════

class EdithWindow {
public:
    HWND hwnd = nullptr;
    HDGLContext glContext;
    HDUIViewport* viewport = nullptr;
    HDFont* font = nullptr;
    HDFont* titleFont = nullptr;

    // Menu system
    HDUIMenu* menuFile = nullptr;
    HDUIMenu* menuEdit = nullptr;
    HDUIMenu* menuView = nullptr;
    HDUIMenu* menuTool = nullptr;
    HDUIMenu* menuMode = nullptr;

    // Dialogs
    HDUIOpenFileBrowser* openDialog = nullptr;
    HDUISaveFileBrowser* saveDialog = nullptr;
    HDUIDialogRecent* recentDialog = nullptr;

    // State
    bool running = true;
    bool needsRender = true;
    int mouseX = 0, mouseY = 0;
    bool mouseLeft = false, mouseRight = false, mouseMiddle = false;

    // Callbacks
    std::function<void()> onRender;
    std::function<void(float)> onTick;
    std::function<void(int, int)> onResize;

    EdithWindow() {
        font = new HDFont(12, "Arial");
        titleFont = new HDFont(14, "Arial");
    }

    ~EdithWindow() {
        delete font;
        delete titleFont;
        delete viewport;
        delete menuFile;
        delete menuEdit;
        delete menuView;
        delete menuTool;
        delete menuMode;
        delete openDialog;
        delete saveDialog;
        delete recentDialog;
    }

    // ═══════════════════════════════════════════════════════════
    // Window creation
    // ═══════════════════════════════════════════════════════════

    bool Create(int x, int y, int width, int height) {
        // Register window class
        WNDCLASSEXA wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        wc.lpfnWndProc = WndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.lpszClassName = EDITH2_WINDOW_CLASS;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

        RegisterClassExA(&wc);

        // Create window
        hwnd = CreateWindowExA(
            0,
            EDITH2_WINDOW_CLASS,
            EDITH2_WINDOW_TITLE,
            WS_OVERLAPPEDWINDOW,
            x, y, width, height,
            nullptr, nullptr,
            GetModuleHandle(nullptr),
            this
        );

        if (!hwnd) return false;

        // Create OpenGL context
        if (!glContext.Create(hwnd, width, height)) {
            MessageBoxA(hwnd, "Failed to create OpenGL context",
                       "Error", MB_OK | MB_ICONERROR);
            return false;
        }

        // Create viewport
        viewport = new HDUIViewport();
        viewport->SetSize(width, height - 60); // Account for menu bar

        // Create menus
        CreateMenus();

        // Create dialogs
        openDialog = new HDUIOpenFileBrowser("Open", L"", "*.*", font);
        saveDialog = new HDUISaveFileBrowser("Save As", L"", "*.*", font);
        recentDialog = new HDUIDialogRecent("Recent Files", 20, font);

        // Show window
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);

        return true;
    }

    // ═══════════════════════════════════════════════════════════
    // Menu creation
    // ═══════════════════════════════════════════════════════════

    void CreateMenus() {
        // File menu
        menuFile = new HDUIMenu(font);
        menuFile->AddChild(new HDUIMenuClick(font, "New", [this]() { OnFileNew(); }));
        menuFile->AddChild(new HDUIMenuClick(font, "Open...", [this]() { OnFileOpen(); }));
        menuFile->AddChild(new HDUIMenuClick(font, "Save", [this]() { OnFileSave(); }));
        menuFile->AddChild(new HDUIMenuClick(font, "Save As...", [this]() { OnFileSaveAs(); }));
        menuFile->AddChild(new HDUIMenuSeparator(font));
        menuFile->AddChild(new HDUIMenuClick(font, "Import Model...", [this]() { OnImportModel(); }));
        menuFile->AddChild(new HDUIMenuClick(font, "Export...", [this]() { OnExport(); }));
        menuFile->AddChild(new HDUIMenuSeparator(font));
        menuFile->AddChild(new HDUIMenuClick(font, "Exit", [this]() { PostQuitMessage(0); }));

        // Edit menu
        menuEdit = new HDUIMenu(font);
        menuEdit->AddChild(new HDUIMenuClick(font, "Undo", []() { hdEUndo(); }));
        menuEdit->AddChild(new HDUIMenuClick(font, "Redo", []() { hdERedo(); }));
        menuEdit->AddChild(new HDUIMenuSeparator(font));
        menuEdit->AddChild(new HDUIMenuClick(font, "Select All", []() { hdESelectAll(); }));
        menuEdit->AddChild(new HDUIMenuClick(font, "Deselect All", []() { hdEDeselectAll(); }));
        menuEdit->AddChild(new HDUIMenuClick(font, "Inverse Selection", []() { hdEInverseSelection(); }));
        menuEdit->AddChild(new HDUIMenuSeparator(font));
        menuEdit->AddChild(new HDUIMenuClick(font, "Delete", []() { hdEDeleteAction(nullptr); }));

        // View menu
        menuView = new HDUIMenu(font);
        menuView->AddChild(new HDUIMenuClick(font, "Frame Selected", []() {}));
        menuView->AddChild(new HDUIMenuClick(font, "Frame All", []() {}));
        menuView->AddChild(new HDUIMenuSeparator(font));
        auto* lightUp = new HDUIMenuToggle(font, "Light Up", &lightUpMode, []() {});
        menuView->AddChild(lightUp);
        menuView->AddChild(new HDUIMenuSeparator(font));
        menuView->AddChild(new HDUIMenuClick(font, "Grid", []() {}));
        menuView->AddChild(new HDUIMenuClick(font, "Wireframe", []() {}));

        // Tool menu
        menuTool = new HDUIMenu(font);
        menuTool->AddChild(new HDUIMenuClick(font, "Select", []() {}));
        menuTool->AddChild(new HDUIMenuClick(font, "Translate", []() {}));
        menuTool->AddChild(new HDUIMenuClick(font, "Rotate", []() {}));
        menuTool->AddChild(new HDUIMenuClick(font, "Scale", []() {}));
        menuTool->AddChild(new HDUIMenuSeparator(font));
        menuTool->AddChild(new HDUIMenuClick(font, "CSG Brush", []() {}));
        menuTool->AddChild(new HDUIMenuClick(font, "Build Solid", [this]() { OnBuildSolid(); }));
        menuTool->AddChild(new HDUIMenuSeparator(font));
        menuTool->AddChild(new HDUIMenuClick(font, "Paint", []() {}));

        // Mode menu
        menuMode = new HDUIMenu(font);
        menuMode->AddChild(new HDUIMenuToggle(font, "Local Mode", &localMode, []() {}));
        menuMode->AddChild(new HDUIMenuToggle(font, "Global Mode", &globalMode, []() {}));
        menuMode->AddChild(new HDUIMenuToggle(font, "Parent Mode", &parentMode, []() {}));
        menuMode->AddChild(new HDUIMenuToggle(font, "Screen Mode", &screenMode, []() {}));
    }

    // ═══════════════════════════════════════════════════════════
    // Menu callbacks
    // ═══════════════════════════════════════════════════════════

    void OnFileNew() {
        // Clear current scene
        needsRender = true;
    }

    void OnFileOpen() {
        if (openDialog) openDialog->Show();
    }

    void OnFileSave() {
        // Save current file
        needsRender = true;
    }

    void OnFileSaveAs() {
        if (saveDialog) saveDialog->Show();
    }

    void OnImportModel() {
        // Import model dialog
    }

    void OnExport() {
        // Export dialog
    }

    void OnBuildSolid() {
        // Build Solid BSP pipeline
        // Shows progress: "Filtering brushes...", "Building bsp...", etc.
    }

    // ═══════════════════════════════════════════════════════════
    // Render
    // ═══════════════════════════════════════════════════════════

    void Render() {
        if (!hwnd) return;

        glContext.BeginFrame(0.1f, 0.1f, 0.12f);

        // Setup 2D projection for UI
        SetupUIProjection(glContext.width, glContext.height);

        // Draw menu bar
        DrawMenuBar2D();

        // Draw viewport
        if (viewport) {
            viewport->OnPaint();
        }

        // Draw dialogs
        if (openDialog && openDialog->visible) openDialog->OnPaint();
        if (saveDialog && saveDialog->visible) saveDialog->OnPaint();
        if (recentDialog && recentDialog->visible) recentDialog->OnPaint();

        glContext.EndFrame();
        needsRender = false;
    }

    void DrawMenuBar2D() {
        // Menu bar background
        HDUIPainter::FillRect(0, 0, glContext.width, 24, 0x333333FF);

        // Menu items
        const char* menus[] = {"File", "Edit", "View", "Tool", "Mode"};
        int menuX = 5;
        for (int i = 0; i < 5; i++) {
            HDUIPainter::PaintText(font, menuX, 4, menus[i], 0xFFFFFFFF);
            menuX += font->GetWidth(menus[i]) + 20;
        }

        // Open menus
        if (menuFile && menuFile->visible) menuFile->OnPaint();
        if (menuEdit && menuEdit->visible) menuEdit->OnPaint();
        if (menuView && menuView->visible) menuView->OnPaint();
        if (menuTool && menuTool->visible) menuTool->OnPaint();
        if (menuMode && menuMode->visible) menuMode->OnPaint();
    }

    // ═══════════════════════════════════════════════════════════
    // Input handling
    // ═══════════════════════════════════════════════════════════

    void OnMouseMove(int x, int y) {
        int dx = x - mouseX;
        int dy = y - mouseY;
        mouseX = x;
        mouseY = y;

        // Check menu hover
        CheckMenuHover(x, y);

        // Forward to viewport
        if (viewport) {
            viewport->OnCursorMove(x, y);
        }

        needsRender = true;
    }

    void OnMouseDown(int button, int x, int y) {
        mouseX = x;
        mouseY = y;

        if (button == 0) mouseLeft = true;
        if (button == 1) mouseRight = true;
        if (button == 2) mouseMiddle = true;

        // Check menu clicks
        if (CheckMenuClick(x, y)) {
            needsRender = true;
            return;
        }

        // Forward to viewport
        if (viewport && y > 24) {
            viewport->OnCursorDown(button, x, y);
        }

        needsRender = true;
    }

    void OnMouseUp(int button, int x, int y) {
        if (button == 0) mouseLeft = false;
        if (button == 1) mouseRight = false;
        if (button == 2) mouseMiddle = false;

        if (viewport) {
            viewport->OnCursorUp(button, x, y);
        }

        needsRender = true;
    }

    void OnMouseWheel(int delta) {
        if (viewport) {
            viewport->OnCursorScroll(mouseX, mouseY, delta);
        }
        needsRender = true;
    }

    void OnKeyDown(int key) {
        // Keyboard shortcuts
        if (key == 'S' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            OnFileSave();
        }
        if (key == 'O' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            OnFileOpen();
        }
        if (key == 'Z' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            hdEUndo();
        }
        if (key == 'Y' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            hdERedo();
        }

        needsRender = true;
    }

    void OnResize(int w, int h) {
        glContext.Resize(w, h);
        if (viewport) viewport->SetSize(w, h - 60);
        if (onResize) onResize(w, h);
        needsRender = true;
    }

    // ═══════════════════════════════════════════════════════════
    // Menu interaction
    // ═══════════════════════════════════════════════════════════

    void CheckMenuHover(int x, int y) {
        // Close all menus if clicking elsewhere
        if (y > 24) {
            if (menuFile) menuFile->Hide();
            if (menuEdit) menuEdit->Hide();
            if (menuView) menuView->Hide();
            if (menuTool) menuTool->Hide();
            if (menuMode) menuMode->Hide();
        }
    }

    bool CheckMenuClick(int x, int y) {
        if (y > 24) return false;

        // Check menu bar items
        const char* menus[] = {"File", "Edit", "View", "Tool", "Mode"};
        HDUIMenu* menuPtrs[] = {menuFile, menuEdit, menuView, menuTool, menuMode};
        int menuX = 5;

        for (int i = 0; i < 5; i++) {
            int menuWidth = font->GetWidth(menus[i]) + 20;
            if (x >= menuX && x < menuX + menuWidth) {
                // Toggle menu
                if (menuPtrs[i] && !menuPtrs[i]->visible) {
                    // Close others
                    for (int j = 0; j < 5; j++) {
                        if (j != i && menuPtrs[j]) menuPtrs[j]->Hide();
                    }
                    menuPtrs[i]->ShowFrom(menuX, 24);
                } else if (menuPtrs[i]) {
                    menuPtrs[i]->Hide();
                }
                return true;
            }
            menuX += menuWidth;
        }

        // Check open menu items
        if (menuFile && menuFile->visible) {
            menuFile->OnCursorDown(0, x, y);
            return true;
        }
        if (menuEdit && menuEdit->visible) {
            menuEdit->OnCursorDown(0, x, y);
            return true;
        }
        if (menuView && menuView->visible) {
            menuView->OnCursorDown(0, x, y);
            return true;
        }
        if (menuTool && menuTool->visible) {
            menuTool->OnCursorDown(0, x, y);
            return true;
        }
        if (menuMode && menuMode->visible) {
            menuMode->OnCursorDown(0, x, y);
            return true;
        }

        return false;
    }

    // ═══════════════════════════════════════════════════════════
    // Message loop
    // ═══════════════════════════════════════════════════════════

    void Run() {
        MSG msg = {};
        while (running) {
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    running = false;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            if (!running) break;

            // Tick
            if (onTick) onTick(1.0f / 60.0f);

            // Render
            if (needsRender) {
                Render();
            }

            Sleep(16); // ~60 FPS
        }
    }

    void Quit() {
        running = false;
        PostQuitMessage(0);
    }

private:
    // Menu state
    bool lightUpMode = true;
    bool localMode = true;
    bool globalMode = false;
    bool parentMode = false;
    bool screenMode = false;

    // ═══════════════════════════════════════════════════════════
    // Window procedure
    // ═══════════════════════════════════════════════════════════

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        EdithWindow* window = nullptr;

        if (msg == WM_NCCREATE) {
            auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
            window = reinterpret_cast<EdithWindow*>(createStruct->lpCreateParams);
            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        } else {
            window = reinterpret_cast<EdithWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        }

        if (window) {
            return window->HandleMessage(hwnd, msg, wParam, lParam);
        }

        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_DESTROY:
                running = false;
                PostQuitMessage(0);
                return 0;

            case WM_SIZE: {
                int w = LOWORD(lParam);
                int h = HIWORD(lParam);
                OnResize(w, h);
                return 0;
            }

            case WM_MOUSEMOVE: {
                int x = GET_X_LPARAM(lParam);
                int y = GET_Y_LPARAM(lParam);
                OnMouseMove(x, y);
                return 0;
            }

            case WM_LBUTTONDOWN:
                OnMouseDown(0, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_RBUTTONDOWN:
                OnMouseDown(1, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_MBUTTONDOWN:
                OnMouseDown(2, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_LBUTTONUP:
                OnMouseUp(0, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_RBUTTONUP:
                OnMouseUp(1, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_MBUTTONUP:
                OnMouseUp(2, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                return 0;

            case WM_MOUSEWHEEL: {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
                OnMouseWheel(delta);
                return 0;
            }

            case WM_KEYDOWN:
                OnKeyDown((int)wParam);
                return 0;

            case WM_PAINT: {
                PAINTSTRUCT ps;
                BeginPaint(hwnd, &ps);
                EndPaint(hwnd, &ps);
                needsRender = true;
                return 0;
            }

            case WM_ERASEBKGND:
                return 1; // Prevent flicker
        }

        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
};
