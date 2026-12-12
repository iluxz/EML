// ═══════════════════════════════════════════════════════════════
// Haydee Engine - File I/O System
// Reconstructed from haydee.dll RE
//
// ORIGINAL BUG: hdStreamFileWrite uses CreateFileA(CREATE_ALWAYS)
// which truncates file to 0 bytes before writing. If crash occurs
// during write, all data is lost.
//
// FIX: Atomic write (temp file -> verify -> backup -> rename)
// ═══════════════════════════════════════════════════════════════

#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <optional>
#include <fstream>
#include <filesystem>
#include <cstdarg>
#include <cstdio>

namespace fs = std::filesystem;

// ═══════════════════════════════════════════════════════════════
// Log system (replaces hdLogFile)
// ═══════════════════════════════════════════════════════════════

class HDLogFile {
    static std::wstring logPath;
    static bool enabled;
public:
    static void SetPath(const wchar_t* path) {
        logPath = path;
        enabled = true;
    }

    static void Write(const char* msg) {
        if (!enabled) return;
        std::ofstream f(logPath.c_str(), std::ios::app);
        if (f) f << msg << "\n";
        OutputDebugStringA(msg);
        OutputDebugStringA("\n");
    }

    static void Writef(const char* fmt, ...) {
        char buf[1024];
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        Write(buf);
    }
};

std::wstring HDLogFile::logPath;
bool HDLogFile::enabled = false;

// ═══════════════════════════════════════════════════════════════
// HDStream - File stream abstraction
// ═══════════════════════════════════════════════════════════════

class HDStream {
public:
    virtual ~HDStream() {}
    virtual size_t Read(void* buffer, size_t size) = 0;
    virtual size_t Write(const void* buffer, size_t size) = 0;
    virtual bool Seek(long offset, int origin) = 0;
    virtual long Tell() = 0;
    virtual long Size() = 0;
    virtual bool Eof() = 0;
    virtual void Close() = 0;
};

// ═══════════════════════════════════════════════════════════════
// HDFileStream - File stream implementation
// ═══════════════════════════════════════════════════════════════

class HDFileStream : public HDStream {
    HANDLE hFile = INVALID_HANDLE_VALUE;
    bool isWrite = false;
public:
    HDFileStream() {}
    ~HDFileStream() { Close(); }

    // Open for reading
    bool OpenRead(const wchar_t* path) {
        hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        isWrite = false;
        return hFile != INVALID_HANDLE_VALUE;
    }

    // ═══════════════════════════════════════════════════════════
    // FIX: Original used CREATE_ALWAYS which truncates file to 0
    // BEFORE writing. If crash happens during write, data is lost.
    //
    // Now uses atomic write pattern:
    // 1. Write to .tmp file
    // 2. Verify tmp file size
    // 3. Backup original to .bak
    // 4. Rename tmp -> original
    // ═══════════════════════════════════════════════════════════
    bool OpenWrite(const wchar_t* path) {
        // Create temp file
        std::wstring tmpPath = std::wstring(path) + L".tmp";
        hFile = CreateFileW(tmpPath.c_str(), GENERIC_WRITE, 0,
                           nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        isWrite = true;
        pendingPath = path;
        pendingTmpPath = tmpPath;
        return hFile != INVALID_HANDLE_VALUE;
    }

    size_t Read(void* buffer, size_t size) override {
        if (hFile == INVALID_HANDLE_VALUE) return 0;
        DWORD bytesRead = 0;
        ReadFile(hFile, buffer, (DWORD)size, &bytesRead, nullptr);
        return bytesRead;
    }

    size_t Write(const void* buffer, size_t size) override {
        if (hFile == INVALID_HANDLE_VALUE) return 0;
        DWORD bytesWritten = 0;
        WriteFile(hFile, buffer, (DWORD)size, &bytesWritten, nullptr);
        return bytesWritten;
    }

    bool Seek(long offset, int origin) override {
        if (hFile == INVALID_HANDLE_VALUE) return false;
        DWORD moveMethod = FILE_BEGIN;
        if (origin == 1) moveMethod = FILE_CURRENT;
        if (origin == 2) moveMethod = FILE_END;
        return SetFilePointer(hFile, offset, nullptr, moveMethod) != INVALID_SET_FILE_POINTER;
    }

    long Tell() override {
        if (hFile == INVALID_HANDLE_VALUE) return 0;
        return SetFilePointer(hFile, 0, nullptr, FILE_CURRENT);
    }

    long Size() override {
        if (hFile == INVALID_HANDLE_VALUE) return 0;
        return GetFileSize(hFile, nullptr);
    }

    bool Eof() override {
        return Tell() >= Size();
    }

    void Close() override {
        if (hFile == INVALID_HANDLE_VALUE) return;

        if (isWrite) {
            FlushFileBuffers(hFile);
            CloseHandle(hFile);
            hFile = INVALID_HANDLE_VALUE;

            // ═══════════════════════════════════════════════════
            // ATOMIC COMMIT: verify -> backup -> rename
            // ═══════════════════════════════════════════════════
            CommitWrite();
        } else {
            CloseHandle(hFile);
            hFile = INVALID_HANDLE_VALUE;
        }
    }

private:
    std::wstring pendingPath;
    std::wstring pendingTmpPath;

    void CommitWrite() {
        // Step 1: Verify temp file exists and has content
        WIN32_FILE_ATTRIBUTE_DATA fad;
        if (!GetFileAttributesExW(pendingTmpPath.c_str(), GetFileExInfoStandard, &fad)) {
            HDLogFile::Writef("HDFileStream: Failed to stat temp file");
            return;
        }
        if (fad.nFileSizeLow == 0 && fad.nFileSizeHigh == 0) {
            HDLogFile::Writef("HDFileStream: Temp file is empty, aborting");
            DeleteFileW(pendingTmpPath.c_str());
            return;
        }

        // Step 2: Backup original if it exists
        if (GetFileAttributesW(pendingPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
            std::wstring bakPath = pendingPath + L".bak";
            DeleteFileW(bakPath.c_str());
            CopyFileW(pendingPath.c_str(), bakPath.c_str(), FALSE);
        }

        // Step 3: Atomic rename
        if (!MoveFileExW(pendingTmpPath.c_str(), pendingPath.c_str(),
                         MOVEFILE_REPLACE_EXISTING)) {
            // Fallback
            DeleteFileW(pendingPath.c_str());
            MoveFileW(pendingTmpPath.c_str(), pendingPath.c_str());
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// Global stream functions (replace original hdStreamFile*)
// ═══════════════════════════════════════════════════════════════

inline HDStream* hdStreamFileRead(const wchar_t* path) {
    auto* stream = new HDFileStream();
    if (!stream->OpenRead(path)) {
        delete stream;
        HDLogFile::Writef("hdStreamFileRead: Failed to open %S", path);
        return nullptr;
    }
    return stream;
}

inline HDStream* hdStreamFileWrite(const wchar_t* path) {
    auto* stream = new HDFileStream();
    if (!stream->OpenWrite(path)) {
        delete stream;
        HDLogFile::Writef("hdStreamFileWrite: Failed to create %S", path);
        return nullptr;
    }
    return stream;
}

// ═══════════════════════════════════════════════════════════════
// File utility functions
// ═══════════════════════════════════════════════════════════════

inline bool hdFileExists(const wchar_t* path) {
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

inline bool hdFileDelete(const wchar_t* path) {
    return DeleteFileW(path) != 0;
}

inline bool hdFileCopy(const wchar_t* src, const wchar_t* dst) {
    return CopyFileW(src, dst, FALSE) != 0;
}

inline bool hdFileMove(const wchar_t* src, const wchar_t* dst) {
    return MoveFileW(src, dst) != 0;
}

inline long hdFileSize(const wchar_t* path) {
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &fad)) return -1;
    return (long)fad.nFileSizeLow;
}

inline bool hdFolderCreate(const char* path) {
    return CreateDirectoryA(path, nullptr) != 0;
}

inline bool hdFolderRemove(const char* path) {
    return RemoveDirectoryA(path) != 0;
}

// Get filename without extension
inline std::wstring hdFileName(const wchar_t* path) {
    std::wstring p(path);
    size_t slash = p.find_last_of(L"\\/");
    size_t dot = p.find_last_of(L'.');
    if (dot == std::wstring::npos || dot < slash) dot = p.size();
    size_t start = (slash == std::wstring::npos) ? 0 : slash + 1;
    return p.substr(start, dot - start);
}

// Get file extension
inline std::wstring hdFileExtension(const wchar_t* path) {
    std::wstring p(path);
    size_t dot = p.find_last_of(L'.');
    size_t slash = p.find_last_of(L"\\/");
    if (dot == std::wstring::npos || dot < slash) return L"";
    return p.substr(dot);
}
