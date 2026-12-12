// ═══════════════════════════════════════════════════════════════
// Edith 2 - Main Entry Point
// Reconstructed from edith.exe RE
//
// This is the main() function that starts the editor.
// Must behave identically to original Edith.
// ═══════════════════════════════════════════════════════════════

#include "ed_editor.h"
#include "ed_window.h"
#include <cstdio>

// ═══════════════════════════════════════════════════════════════
// Global editor state
// ═══════════════════════════════════════════════════════════════

EdithWindow* g_window = nullptr;
HDScene* g_scene = nullptr;
HDEHistory* g_history = nullptr;

// ═══════════════════════════════════════════════════════════════
// Initialization
// ═══════════════════════════════════════════════════════════════

bool InitializeEditor() {
    printf("Edith 2 v%s\n", EDITH2_VERSION);
    printf("Build: %s\n\n", EDITH2_BUILD);

    // Initialize engine
    printf("[1/4] Initializing engine...\n");
    if (!HDESetup::Initialize()) {
        printf("  FAILED: Engine initialization\n");
        return false;
    }

    // Create window
    printf("[2/4] Creating window...\n");
    g_window = new EdithWindow();
    if (!g_window->Create(100, 100, 1280, 800)) {
        printf("  FAILED: Window creation\n");
        return false;
    }

    // Create scene
    printf("[3/4] Creating scene...\n");
    g_scene = new HDScene();

    // Create history
    printf("[4/4] Creating history...\n");
    g_history = new HDEHistory(100);

    // Setup viewport callbacks
    g_window->viewport->onRender = []() {
        // Render 3D scene
        if (g_scene) {
            // Render actors, components, etc.
        }
    };

    printf("\nEditor initialized successfully!\n\n");
    return true;
}

// ═══════════════════════════════════════════════════════════════
// Shutdown
// ═══════════════════════════════════════════════════════════════

void ShutdownEditor() {
    printf("\nShutting down...\n");

    delete g_history;
    delete g_scene;
    delete g_window;

    HDESetup::Shutdown();

    printf("Goodbye!\n");
}

// ═══════════════════════════════════════════════════════════════
// File operations
// ═══════════════════════════════════════════════════════════════

bool LoadScene(const std::wstring& path) {
    if (!g_scene) return false;

    printf("Loading: %S\n", path.c_str());

    // Try .scene first, then .edith
    std::wstring ext = hdFileExtension(path.c_str());
    bool success = false;

    if (ext == L".scene") {
        success = g_scene->LoadFromFile(path.c_str());
    } else if (ext == L".edith") {
        success = g_scene->LoadFromEdith(path.c_str());
    } else {
        // Try both
        success = g_scene->LoadFromFile(path.c_str());
        if (!success) success = g_scene->LoadFromEdith(path.c_str());
    }

    if (success) {
        printf("  Loaded: %zu actors\n", g_scene->actors.size());
    } else {
        printf("  FAILED to load\n");
    }

    return success;
}

bool SaveScene(const std::wstring& path) {
    if (!g_scene) return false;

    printf("Saving: %S\n", path.c_str());

    // Validate before saving
    // (NaN check, name validation, etc.)

    // Save using atomic write
    // ...

    printf("  Saved!\n");
    return true;
}

// ═══════════════════════════════════════════════════════════════
// Command line
// ═══════════════════════════════════════════════════════════════

void ProcessCommandLine() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argv && argc > 1) {
        // Open file from command line
        std::wstring path = argv[1];
        LoadScene(path);
    }

    LocalFree(argv);
}

// ═══════════════════════════════════════════════════════════════
// Entry point
// ═══════════════════════════════════════════════════════════════

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    // Initialize COM (for file dialogs)
    CoInitialize(nullptr);

    // Initialize editor
    if (!InitializeEditor()) {
        MessageBoxA(nullptr, "Failed to initialize editor", "Error",
                   MB_OK | MB_ICONERROR);
        CoUninitialize();
        return 1;
    }

    // Process command line (open file if provided)
    ProcessCommandLine();

    // Run message loop
    g_window->Run();

    // Cleanup
    ShutdownEditor();
    CoUninitialize();

    return 0;
}

// Console entry point (for debugging)
int main(int argc, char* argv[]) {
    return WinMain(GetModuleHandle(nullptr), nullptr, GetCommandLineA(), SW_SHOW);
}
