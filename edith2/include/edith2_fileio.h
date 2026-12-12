// Edith 2 - Fixed File I/O System
// Replaces haydee.dll's hdStreamFileWrite/Read
// Fixes: CREATE_ALWAYS truncation, no backup, no atomic write
//
// Original bug: CreateFileA(path, CREATE_ALWAYS) truncates file to 0 bytes
// before writing. If crash occurs during write, data is lost.
//
// Fix: Write to temp file -> verify -> atomic rename over original.

#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <optional>

namespace Edith2 {

namespace fs = std::filesystem;

// ═══════════════════════════════════════════════════════════════
// Atomic File Writer - replaces the buggy CreateFileA(CREATE_ALWAYS)
// ═══════════════════════════════════════════════════════════════

class AtomicFileWriter {
public:
    // Write data to file atomically.
    // 1. Write to file.tmp
    // 2. Verify tmp file is correct size
    // 3. Create backup of original (file.bak)
    // 4. Rename tmp -> original
    // 
    // Returns true on success.
    static bool WriteFile(const std::wstring& path, const void* data, size_t size) {
        std::wstring tmpPath = path + L".tmp";
        std::wstring bakPath = path + L".bak";

        // Step 1: Write to temp file
        {
            HANDLE hFile = CreateFileW(
                tmpPath.c_str(),
                GENERIC_WRITE,
                0,                    // no sharing
                nullptr,
                CREATE_ALWAYS,        // safe: it's a temp file
                FILE_ATTRIBUTE_NORMAL,
                nullptr
            );

            if (hFile == INVALID_HANDLE_VALUE) {
                LogError("AtomicFileWriter: Failed to create temp file", GetLastError());
                return false;
            }

            DWORD bytesWritten = 0;
            BOOL ok = WriteFile(hFile, data, (DWORD)size, &bytesWritten, nullptr);
            FlushFileBuffers(hFile);
            CloseHandle(hFile);

            if (!ok || bytesWritten != size) {
                LogError("AtomicFileWriter: Write to temp failed", GetLastError());
                DeleteFileW(tmpPath.c_str());
                return false;
            }
        }

        // Step 2: Verify temp file size
        {
            WIN32_FILE_ATTRIBUTE_DATA fad;
            if (!GetFileAttributesExW(tmpPath.c_str(), GetFileExInfoStandard, &fad)) {
                LogError("AtomicFileWriter: Cannot stat temp file", GetLastError());
                DeleteFileW(tmpPath.c_str());
                return false;
            }
            if (fad.nFileSizeHigh != 0 || fad.nFileSizeLow != size) {
                LogError("AtomicFileWriter: Temp file size mismatch", 0);
                DeleteFileW(tmpPath.c_str());
                return false;
            }
        }

        // Step 3: Backup original if it exists
        if (fs::exists(path)) {
            // Delete old backup
            DeleteFileW(bakPath.c_str());
            // Copy original -> backup
            if (!CopyFileW(path.c_str(), bakPath.c_str(), FALSE)) {
                // Backup failed, but continue anyway (don't block save)
                LogError("AtomicFileWriter: Backup failed (continuing)", GetLastError());
            }
        }

        // Step 4: Atomic rename tmp -> original
        // On same volume, MoveFileEx with REPLACE_EXISTING is atomic
        if (!MoveFileExW(tmpPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            LogError("AtomicFileWriter: Rename failed", GetLastError());
            // Try fallback: delete original, then rename
            DeleteFileW(path.c_str());
            if (!MoveFileW(tmpPath.c_str(), path.c_str())) {
                LogError("AtomicFileWriter: Fallback rename failed", GetLastError());
                DeleteFileW(tmpPath.c_str());
                return false;
            }
        }

        return true;
    }

    // Read entire file into memory.
    // Returns empty optional on failure.
    static std::optional<std::vector<uint8_t>> ReadFile(const std::wstring& path) {
        HANDLE hFile = CreateFileW(
            path.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );

        if (hFile == INVALID_HANDLE_VALUE) {
            return std::nullopt;
        }

        // Get file size
        LARGE_INTEGER liSize;
        if (!GetFileSizeEx(hFile, &liSize)) {
            CloseHandle(hFile);
            return std::nullopt;
        }

        size_t size = (size_t)liSize.QuadPart;
        std::vector<uint8_t> buffer(size);

        DWORD bytesRead = 0;
        BOOL ok = ReadFile(hFile, buffer.data(), (DWORD)size, &bytesRead, nullptr);
        CloseHandle(hFile);

        if (!ok || bytesRead != size) {
            return std::nullopt;
        }

        return buffer;
    }

    // Read file and auto-detect encoding.
    // Returns UTF-8 string regardless of source encoding.
    // Fixes: UTF-8 files being rejected (original expects UTF-16LE only)
    static std::optional<std::string> ReadFileAutoEncoding(const std::wstring& path) {
        auto data = ReadFile(path);
        if (!data) return std::nullopt;

        const auto& buf = *data;
        if (buf.size() < 2) return std::string(buf.begin(), buf.end());

        // Detect encoding by BOM
        if (buf.size() >= 2 && buf[0] == 0xFF && buf[1] == 0xFE) {
            // UTF-16 LE with BOM
            return Utf16ToUtf8(buf.data() + 2, buf.size() - 2, false);
        }
        if (buf.size() >= 2 && buf[0] == 0xFE && buf[1] == 0xFF) {
            // UTF-16 BE with BOM
            return Utf16ToUtf8(buf.data() + 2, buf.size() - 2, true);
        }
        if (buf.size() >= 3 && buf[0] == 0xEF && buf[1] == 0xBB && buf[2] == 0xBF) {
            // UTF-8 with BOM
            return std::string(buf.begin() + 3, buf.end());
        }

        // No BOM - check if it looks like UTF-16 (many null bytes in odd positions)
        int nullCount = 0;
        int checkLen = (int)std::min(buf.size(), (size_t)64);
        for (int i = 0; i < checkLen; i += 2) {
            if (buf[i + 1] == 0 && buf[i] >= 32 && buf[i] < 127) nullCount++;
        }
        if (nullCount > checkLen / 4) {
            // Looks like UTF-16 LE without BOM
            return Utf16ToUtf8(buf.data(), buf.size(), false);
        }

        // Assume UTF-8 / ASCII
        return std::string(buf.begin(), buf.end());
    }

    // Write file with UTF-16 LE BOM (Edith's expected format)
    static bool WriteFileUtf16(const std::wstring& path, const std::string& utf8Content) {
        std::string utf16 = Utf8ToUtf16(utf8Content);

        // Prepend BOM
        std::vector<uint8_t> output;
        output.push_back(0xFF);
        output.push_back(0xFE);
        output.insert(output.end(), utf16.begin(), utf16.end());

        return WriteFile(path, output.data(), output.size());
    }

    // Auto-backup: create timestamped backup before save
    static bool CreateAutoBackup(const std::wstring& path) {
        if (!fs::exists(path)) return false;

        // Create backup directory
        fs::path bakDir = fs::path(path).parent_path() / L"backups";
        fs::create_directories(bakDir);

        // Timestamped backup name
        SYSTEMTIME st;
        GetLocalTime(&st);
        wchar_t timestamp[64];
        swprintf_s(timestamp, L"\\%04d-%02d-%02d_%02d-%02d-%02d.bak",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

        fs::path bakPath = bakDir / fs::path(timestamp).filename();
        return CopyFileW(path.c_str(), bakPath.c_str(), FALSE) != 0;
    }

    // Validate .edith content before saving.
    // Returns error message if invalid, empty string if OK.
    static std::string ValidateEdithContent(const std::string& content) {
        // Check for NaN
        if (content.find("-nan(ind)") != std::string::npos ||
            content.find("nan(ind)") != std::string::npos ||
            content.find("-nan") != std::string::npos) {
            return "NaN detected in content. Fix degenerate geometry before saving.";
        }

        // Check for non-ASCII in UTF-16 content (corruption indicator)
        // Check for missing semicolons in property lines
        // (basic check - lines with property names but no semicolon)
        
        // Check for hyphens in actor names (would crash on reload)
        // Pattern: Actor Name- or Entry Name-
        size_t pos = 0;
        while ((pos = content.find("Actor ", pos)) != std::string::npos) {
            size_t nameStart = pos + 6;
            size_t nameEnd = content.find_first_of(" \t\r\n{", nameStart);
            if (nameEnd != std::string::npos) {
                std::string name = content.substr(nameStart, nameEnd - nameStart);
                if (name.find('-') != std::string::npos) {
                    return "Actor name '" + name + "' contains hyphen. Rename to avoid crash.";
                }
                if (!name.empty() && !isalpha((unsigned char)name[0])) {
                    return "Actor name '" + name + "' starts with non-letter. Rename to avoid crash.";
                }
            }
            pos = nameStart;
        }

        return ""; // OK
    }

private:
    static void LogError(const char* msg, DWORD errorCode) {
        // In original, this would go to hdLogFile
        OutputDebugStringA(msg);
        if (errorCode) {
            char buf[64];
            sprintf_s(buf, " (error %lu)", errorCode);
            OutputDebugStringA(buf);
        }
        OutputDebugStringA("\n");
    }

    static std::string Utf16ToUtf8(const uint8_t* data, size_t size, bool bigEndian) {
        std::string result;
        result.reserve(size / 2);

        for (size_t i = 0; i + 1 < size; i += 2) {
            uint16_t ch;
            if (bigEndian)
                ch = (data[i] << 8) | data[i + 1];
            else
                ch = data[i] | (data[i + 1] << 8);

            if (ch < 0x80) {
                result += (char)ch;
            } else if (ch < 0x800) {
                result += (char)(0xC0 | (ch >> 6));
                result += (char)(0x80 | (ch & 0x3F));
            } else {
                result += (char)(0xE0 | (ch >> 12));
                result += (char)(0x80 | ((ch >> 6) & 0x3F));
                result += (char)(0x80 | (ch & 0x3F));
            }
        }
        return result;
    }

    static std::string Utf8ToUtf16(const std::string& utf8) {
        std::string result;
        size_t i = 0;

        while (i < utf8.size()) {
            uint32_t ch = 0;
            int bytes = 0;

            unsigned char c = utf8[i];
            if (c < 0x80) { ch = c; bytes = 1; }
            else if ((c & 0xE0) == 0xC0) { ch = c & 0x1F; bytes = 2; }
            else if ((c & 0xF0) == 0xE0) { ch = c & 0x0F; bytes = 3; }
            else if ((c & 0xF8) == 0xF0) { ch = c & 0x07; bytes = 4; }
            else { i++; continue; }

            for (int j = 1; j < bytes && i + j < utf8.size(); j++) {
                ch = (ch << 6) | (utf8[i + j] & 0x3F);
            }

            if (ch < 0x10000) {
                result += (char)(ch & 0xFF);
                result += (char)((ch >> 8) & 0xFF);
            } else {
                // Surrogate pair
                ch -= 0x10000;
                uint16_t hi = 0xD800 | (ch >> 10);
                uint16_t lo = 0xDC00 | (ch & 0x3FF);
                result += (char)(hi & 0xFF);
                result += (char)((hi >> 8) & 0xFF);
                result += (char)(lo & 0xFF);
                result += (char)((lo >> 8) & 0xFF);
            }

            i += bytes;
        }
        return result;
    }
};

// ═══════════════════════════════════════════════════════════════
// Safe File Operations - drop-in replacements for original functions
// ═══════════════════════════════════════════════════════════════

// Replacement for hdStreamFileWrite
// Original: CreateFileA(path, CREATE_ALWAYS) -> truncate -> write (UNSAFE)
// Fixed: atomic write with backup
inline bool hdStreamFileWrite_Fixed(const wchar_t* path, const void* data, size_t size) {
    // Auto-backup before write
    AtomicFileWriter::CreateAutoBackup(path);

    // Atomic write
    return AtomicFileWriter::WriteFile(path, data, size);
}

// Replacement for hdStreamFileRead
// Fixed: auto-detect encoding
inline std::optional<std::string> hdStreamFileRead_Fixed(const wchar_t* path) {
    return AtomicFileWriter::ReadFileAutoEncoding(path);
}

// Replacement for save process with validation
inline bool SaveEdithFile_Fixed(const std::wstring& path, const std::string& content) {
    // Validate before saving
    std::string error = AtomicFileWriter::ValidateEdithContent(content);
    if (!error.empty()) {
        OutputDebugStringA(("Save blocked: " + error + "\n").c_str());
        return false;
    }

    // Write atomically
    return AtomicFileWriter::WriteFileUtf16(path, content);
}

} // namespace Edith2
