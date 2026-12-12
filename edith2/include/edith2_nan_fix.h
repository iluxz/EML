// Edith 2 - NaN Corruption Fix
// Replaces buggy tangent/binormal calculation that produces -nan(ind)
//
// Original bug: GenerateTangents/GenerateNormals on degenerate triangles
// (zero-area faces) produces NaN, which gets written to file.
// File becomes unreadable on reload.
//
// Fix: Detect and sanitize NaN/Inf before writing.

#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace Edith2 {

// ═══════════════════════════════════════════════════════════════
// Float sanitization
// ═══════════════════════════════════════════════════════════════

inline bool IsFinite(float f) {
    return std::isfinite(f);
}

inline bool IsNaN(float f) {
    return std::isnan(f);
}

inline float SanitizeFloat(float f) {
    if (!std::isfinite(f)) return 0.0f;
    return f;
}

// Sanitize a 3-component vector
inline void SanitizeFloat3(float* v) {
    for (int i = 0; i < 3; i++) {
        if (!std::isfinite(v[i])) v[i] = 0.0f;
    }
}

// ═══════════════════════════════════════════════════════════════
// Degenerate triangle detection
// ═══════════════════════════════════════════════════════════════

struct Float3 {
    float x, y, z;
};

// Calculate triangle area (cross product magnitude / 2)
inline float TriangleArea(const Float3& a, const Float3& b, const Float3& c) {
    float abx = b.x - a.x, aby = b.y - a.y, abz = b.z - a.z;
    float acx = c.x - a.x, acy = c.y - a.y, acz = c.z - a.z;
    
    float cx = aby * acz - abz * acy;
    float cy = abz * acx - abx * acz;
    float cz = abx * acy - aby * acx;
    
    return 0.5f * sqrtf(cx * cx + cy * cy + cz * cz);
}

inline bool IsDegenerateTriangle(const Float3& a, const Float3& b, const Float3& c, float epsilon = 1e-6f) {
    return TriangleArea(a, b, c) < epsilon;
}

// Check if two vertices are at the same position
inline bool IsDuplicateVertex(const Float3& a, const Float3& b, float epsilon = 1e-6f) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return (dx * dx + dy * dy + dz * dz) < (epsilon * epsilon);
}

// ═══════════════════════════════════════════════════════════════
// Safe tangent/binormal calculation
// ═══════════════════════════════════════════════════════════════

struct TangentData {
    float tangent[3];
    float binormal[3];
};

// Calculate tangent and binormal for a triangle, safely.
// Returns false if triangle is degenerate (caller should skip or use defaults).
inline bool SafeCalculateTangentBinormal(
    const Float3& v0, const Float3& v1, const Float3& v2,
    float u0, float v0_uv, float u1, float v1_uv, float u2, float v2_uv,
    TangentData& out)
{
    // Check for degenerate triangle
    if (IsDegenerateTriangle(v0, v1, v2)) {
        // Use default tangent (X axis) and binormal (Y axis)
        out.tangent[0] = 1.0f; out.tangent[1] = 0.0f; out.tangent[2] = 0.0f;
        out.binormal[0] = 0.0f; out.binormal[1] = 1.0f; out.binormal[2] = 0.0f;
        return false;
    }

    // Edge vectors
    float e1x = v1.x - v0.x, e1y = v1.y - v0.y, e1z = v1.z - v0.z;
    float e2x = v2.x - v0.x, e2y = v2.y - v0.y, e2z = v2.z - v0.z;

    // UV deltas
    float du1 = u1 - u0, dv1 = v1_uv - v0_uv;
    float du2 = u2 - u0, dv2 = v2_uv - v0_uv;

    // Determinant
    float det = du1 * dv2 - du2 * dv1;

    if (fabsf(det) < 1e-8f) {
        // Degenerate UVs - use default
        out.tangent[0] = 1.0f; out.tangent[1] = 0.0f; out.tangent[2] = 0.0f;
        out.binormal[0] = 0.0f; out.binormal[1] = 1.0f; out.binormal[2] = 0.0f;
        return false;
    }

    float invDet = 1.0f / det;

    // Tangent
    out.tangent[0] = (dv2 * e1x - dv1 * e2x) * invDet;
    out.tangent[1] = (dv2 * e1y - dv1 * e2y) * invDet;
    out.tangent[2] = (dv2 * e1z - dv1 * e2z) * invDet;

    // Binormal
    out.binormal[0] = (du1 * e2x - du2 * e1x) * invDet;
    out.binormal[1] = (du1 * e2y - du2 * e1y) * invDet;
    out.binormal[2] = (du1 * e2z - du2 * e1z) * invDet;

    // Sanitize results
    SanitizeFloat3(out.tangent);
    SanitizeFloat3(out.binormal);

    // Normalize
    float tLen = sqrtf(out.tangent[0]*out.tangent[0] + out.tangent[1]*out.tangent[1] + out.tangent[2]*out.tangent[2]);
    if (tLen > 1e-8f) {
        out.tangent[0] /= tLen;
        out.tangent[1] /= tLen;
        out.tangent[2] /= tLen;
    } else {
        out.tangent[0] = 1.0f; out.tangent[1] = 0.0f; out.tangent[2] = 0.0f;
    }

    float bLen = sqrtf(out.binormal[0]*out.binormal[0] + out.binormal[1]*out.binormal[1] + out.binormal[2]*out.binormal[2]);
    if (bLen > 1e-8f) {
        out.binormal[0] /= bLen;
        out.binormal[1] /= bLen;
        out.binormal[2] /= bLen;
    } else {
        out.binormal[0] = 0.0f; out.binormal[1] = 1.0f; out.binormal[2] = 0.0f;
    }

    return true;
}

// ═══════════════════════════════════════════════════════════════
// Pre-save validator - scans entire file content for NaN
// ═══════════════════════════════════════════════════════════════

// Check if a string contains NaN representations
inline bool ContainsNaN(const char* str) {
    // Check for common NaN representations
    if (strstr(str, "nan") != nullptr) return true;
    if (strstr(str, "NaN") != nullptr) return true;
    if (strstr(str, "-nan") != nullptr) return true;
    if (strstr(str, "1.#INF") != nullptr) return true;
    if (strstr(str, "-1.#IND") != nullptr) return true;
    return false;
}

// Sanitize float string: replace NaN/Inf with 0.0
inline std::string SanitizeFloatString(const std::string& input) {
    std::string result = input;
    
    // Replace NaN patterns with 0.0
    size_t pos;
    while ((pos = result.find("-nan(ind)")) != std::string::npos) {
        result.replace(pos, 10, "0.0");
    }
    while ((pos = result.find("nan(ind)")) != std::string::npos) {
        result.replace(pos, 8, "0.0");
    }
    while ((pos = result.find("-nan")) != std::string::npos) {
        result.replace(pos, 4, "0.0");
    }
    while ((pos = result.find("1.#INF")) != std::string::npos) {
        result.replace(pos, 6, "0.0");
    }
    while ((pos = result.find("-1.#IND")) != std::string::npos) {
        result.replace(pos, 7, "0.0");
    }
    
    return result;
}

} // namespace Edith2
