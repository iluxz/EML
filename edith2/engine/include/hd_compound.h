// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Compound/Collision System
// Reconstructed from haydee.dll RE
// Handles HD_COMPOUND format (.compound files)
//
// Format: HD_COMPOUND header + collision shapes (84 bytes each)
// Each shape: size(3f) + rotation(3x3f) + position(3f) + extra
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include "hd_fileio.h"
#include <vector>

// ═══════════════════════════════════════════════════════════════
// Collision shape types
// ═══════════════════════════════════════════════════════════════

enum class CollisionShapeType {
    Box,        // Axis-aligned box (most common)
    Sphere,     // Sphere
    Capsule,    // Capsule (for characters)
    ConvexHull, // Convex hull (for complex shapes)
};

// ═══════════════════════════════════════════════════════════════
// CollisionShape - single collision primitive
// ═══════════════════════════════════════════════════════════════

struct CollisionShape {
    CollisionShapeType type = CollisionShapeType::Box;
    HDFloat3 size = {1, 1, 1};      // box dimensions
    float radius = 0.5f;             // sphere/capsule radius
    float height = 1.0f;             // capsule height
    HDFloat3 position = {0, 0, 0};   // local position
    HDMat4 rotation;                 // local rotation (identity by default)

    // For box: size = full dimensions
    // For sphere: radius = radius
    // For capsule: radius + height
    // For convex hull: points array (not stored here)
};

// ═══════════════════════════════════════════════════════════════
// HDCompound - collection of collision shapes
// ═══════════════════════════════════════════════════════════════

class HDCompound {
public:
    std::vector<CollisionShape> shapes;

    // Load from .compound file (HD_COMPOUND format)
    bool LoadFromFile(const wchar_t* path) {
        HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ,
                                   nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        DWORD fileSize = GetFileSize(hFile, nullptr);
        std::vector<uint8_t> data(fileSize);
        DWORD bytesRead = 0;
        ReadFile(hFile, data.data(), fileSize, &bytesRead, nullptr);
        CloseHandle(hFile);

        return ParseHDCompound(data.data(), fileSize);
    }

    // Parse HD_COMPOUND binary format
    bool ParseHDCompound(const uint8_t* data, size_t size) {
        if (size < 32) return false;
        if (memcmp(data, "HD_COMPOUND", 11) != 0) return false;

        // Header
        uint32_t numShapes = *(const uint32_t*)(data + 20);

        // Parse shapes (84 bytes each, starting at 0x20)
        const uint32_t SHAPE_SIZE = 84;
        shapes.clear();
        shapes.reserve(numShapes);

        for (uint32_t i = 0; i < numShapes; i++) {
            size_t offset = 0x20 + (size_t)i * SHAPE_SIZE;
            if (offset + SHAPE_SIZE > size) break;

            CollisionShape shape;
            const float* f = (const float*)(data + offset);

            // Size (3 floats)
            shape.size.x = std::isfinite(f[0]) ? f[0] : 1.0f;
            shape.size.y = std::isfinite(f[1]) ? f[1] : 1.0f;
            shape.size.z = std::isfinite(f[2]) ? f[2] : 1.0f;

            // Rotation matrix (9 floats starting at offset 12)
            float rot[9];
            for (int j = 0; j < 9; j++) {
                rot[j] = std::isfinite(f[3 + j]) ? f[3 + j] : (j % 4 == 0 ? 1.0f : 0.0f);
            }
            // Store as column-major 4x4
            shape.rotation.m[0] = rot[0]; shape.rotation.m[1] = rot[3]; shape.rotation.m[2] = rot[6];
            shape.rotation.m[4] = rot[1]; shape.rotation.m[5] = rot[4]; shape.rotation.m[6] = rot[7];
            shape.rotation.m[8] = rot[2]; shape.rotation.m[9] = rot[5]; shape.rotation.m[10] = rot[8];
            shape.rotation.m[15] = 1.0f;

            // Position (3 floats at offset 48)
            shape.position.x = std::isfinite(f[12]) ? f[12] : 0.0f;
            shape.position.y = std::isfinite(f[13]) ? f[13] : 0.0f;
            shape.position.z = std::isfinite(f[14]) ? f[14] : 0.0f;

            shapes.push_back(shape);
        }

        return !shapes.empty();
    }

    // Get world-space bounds of all shapes
    HDBounds GetWorldBounds(const HDMat4& transform) const {
        HDBounds bounds;
        for (const auto& shape : shapes) {
            // Transform box corners
            HDFloat3 half = shape.size * 0.5f;
            for (int dx = -1; dx <= 1; dx += 2) {
                for (int dy = -1; dy <= 1; dy += 2) {
                    for (int dz = -1; dz <= 1; dz += 2) {
                        HDFloat3 local = {
                            shape.position.x + dx * half.x,
                            shape.position.y + dy * half.y,
                            shape.position.z + dz * half.z
                        };
                        HDFloat3 world = transform.TransformPoint(local);
                        bounds.Expand(world);
                    }
                }
            }
        }
        return bounds;
    }
};

// ═══════════════════════════════════════════════════════════════
// Factory functions
// ═══════════════════════════════════════════════════════════════

inline HDCompound* hdCompoundCreate(HDMeshInfo* info, HDCompound** outCompound) {
    auto* compound = new HDCompound();
    if (outCompound) *outCompound = compound;
    return compound;
}

inline bool hdCompoundLoad(const wchar_t* path, HDCompound** outCompound) {
    auto* compound = new HDCompound();
    if (!compound->LoadFromFile(path)) {
        delete compound;
        return false;
    }
    if (outCompound) *outCompound = compound;
    return true;
}
