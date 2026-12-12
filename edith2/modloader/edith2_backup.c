/*
 * Edith 2 - Backup DLL (fixed with trampoline)
 * 
 * The bug: hook called original at same patched address = infinite recursion.
 * The fix: create a trampoline that executes original 5 bytes + jmp back.
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

// ═══════════════════════════════════════════════════════════════
// Globals
// ═══════════════════════════════════════════════════════════════

static HMODULE g_hHaydee = NULL;

// Trampoline buffers (original 5 bytes + jmp back = 10 bytes)
static unsigned char tramp_A[16];
static unsigned char tramp_W[16];
static void* orig_hdStreamFileWrite_A = NULL;
static void* orig_hdStreamFileWrite_W = NULL;

// ═══════════════════════════════════════════════════════════════
// Trampoline creation
// ═══════════════════════════════════════════════════════════════

static void* CreateTrampoline(DWORD rva, unsigned char* trampBuf) {
    DWORD funcAddr = (DWORD)g_hHaydee + rva;
    DWORD oldProtect;
    
    // Make source readable
    VirtualProtect((void*)funcAddr, 16, PAGE_EXECUTE_READWRITE, &oldProtect);
    
    // Copy first 6 bytes (must land on instruction boundary)
    // 55 8B EC 56 6A 00 = push ebp; mov ebp,esp; push esi; push 0
    // 6 bytes = complete instructions (5 bytes would split push 0)
    memcpy(trampBuf, (void*)funcAddr, 6);
    
    // Add JMP back to original function + 6
    trampBuf[6] = 0xE9;  // jmp rel32
    DWORD jmpBack = (funcAddr + 6) - ((DWORD)trampBuf + 6 + 5);
    memcpy(trampBuf + 7, &jmpBack, 4);
    
    // Make trampoline executable
    DWORD trampProtect;
    VirtualProtect(trampBuf, 16, PAGE_EXECUTE_READWRITE, &trampProtect);
    FlushInstructionCache(GetCurrentProcess(), trampBuf, 16);
    
    VirtualProtect((void*)funcAddr, 16, oldProtect, &oldProtect);
    
    return trampBuf;
}

// ═══════════════════════════════════════════════════════════════
// Backup function
// ═══════════════════════════════════════════════════════════════

static void BackupFileA(const char* path) {
    if (!path || !*path) return;
    
    char backupPath[MAX_PATH];
    snprintf(backupPath, MAX_PATH, "%s.backup", path);
    
    DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) return;
    
    CopyFileA(path, backupPath, FALSE);
    
    FILE* f = fopen("C:\\Users\\Can\\AppData\\Local\\Temp\\opencode\\edith2_backup.log", "a");
    if (f) {
        fprintf(f, "[Edith2] Backed up: %s\n", path);
        fclose(f);
    }
}

static void BackupFileW(const wchar_t* path) {
    if (!path || !*path) return;
    
    wchar_t backupPath[MAX_PATH];
    swprintf_s(backupPath, MAX_PATH, L"%s.backup", path);
    
    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) return;
    
    CopyFileW(path, backupPath, FALSE);
    
    FILE* f = fopen("C:\\Users\\Can\\AppData\\Local\\Temp\\opencode\\edith2_backup.log", "a");
    if (f) {
        fprintf(f, "[Edith2] Backed up (wide)\n");
        fclose(f);
    }
}

// ═══════════════════════════════════════════════════════════════
// Hooked functions - call trampoline, NOT original address
// ═══════════════════════════════════════════════════════════════

typedef void* (__stdcall *fn_write_A)(const char*);
typedef void* (__stdcall *fn_write_W)(const wchar_t*);

void* __stdcall hook_hdStreamFileWrite_A(const char* path) {
    BackupFileA(path);
    // Call TRAMPOLINE (original 5 bytes + jmp back), not the patched address
    return ((fn_write_A)tramp_A)(path);
}

void* __stdcall hook_hdStreamFileWrite_W(const wchar_t* path) {
    BackupFileW(path);
    return ((fn_write_W)tramp_W)(path);
}

// ═══════════════════════════════════════════════════════════════
// Hook installation
// ═══════════════════════════════════════════════════════════════

static BOOL InstallHook(DWORD rva, void* hookFunc, unsigned char* trampBuf, void** trampOut) {
    if (!g_hHaydee) return FALSE;
    
    // Create trampoline FIRST (copies original bytes before we patch)
    *trampOut = CreateTrampoline(rva, trampBuf);
    
    DWORD funcAddr = (DWORD)g_hHaydee + rva;
    DWORD oldProtect;
    
    if (!VirtualProtect((void*)funcAddr, 5, PAGE_EXECUTE_READWRITE, &oldProtect))
        return FALSE;
    
    // Patch with JMP to our hook
    DWORD offset = (DWORD)hookFunc - funcAddr - 5;
    unsigned char jump[5] = { 0xE9, 0, 0, 0, 0 };
    memcpy(jump + 1, &offset, 4);
    memcpy((void*)funcAddr, jump, 5);
    
    FlushInstructionCache(GetCurrentProcess(), (void*)funcAddr, 5);
    VirtualProtect((void*)funcAddr, 5, oldProtect, &oldProtect);
    
    return TRUE;
}

// ═══════════════════════════════════════════════════════════════
// DllMain
// ═══════════════════════════════════════════════════════════════

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        
        g_hHaydee = GetModuleHandleA("haydee.dll");
        if (!g_hHaydee) return TRUE;
        
        // Hook hdStreamFileWrite(char*) at RVA 0x1AA280
        InstallHook(0x1AA280, (void*)hook_hdStreamFileWrite_A, tramp_A, &orig_hdStreamFileWrite_A);
        
        // Hook hdStreamFileWrite(wchar_t*) at RVA 0x1AA2D0
        InstallHook(0x1AA2D0, (void*)hook_hdStreamFileWrite_W, tramp_W, &orig_hdStreamFileWrite_W);
        
        FILE* log = fopen("C:\\Users\\Can\\AppData\\Local\\Temp\\opencode\\edith2_loaded.txt", "w");
        if (log) {
            fprintf(log, "Edith 2 Backup DLL v2 (trampoline) loaded\n");
            fprintf(log, "haydee.dll base: 0x%08lX\n", (unsigned long)g_hHaydee);
            fprintf(log, "Trampoline A: %p\n", tramp_A);
            fprintf(log, "Trampoline W: %p\n", tramp_W);
            fclose(log);
        }
    }
    return TRUE;
}
