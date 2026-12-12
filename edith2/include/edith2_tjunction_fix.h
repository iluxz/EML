// Edith 2 - BSP T-Junction Fix
// Fixes: T-junction fixing creates -nan(ind) from degenerate triangles
//
// Original bug: During "Fixing t-junction..." step, subdividing faces
// at T-junctions can create zero-area triangles. The tangent calculation
// on these produces NaN.
//
// Fix: Skip degenerate triangles during T-junction resolution.

#pragma once
#include <cmath>
#include <vector>
#include <cstdint>

namespace Edith2 {

// ═══════════════════════════════════════════════════════════════
// T-Junction Fixer (safe version)
// ═══════════════════════════════════════════════════════════════

struct Vec3 {
    float x, y, z;
    
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    
    float Dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    
    Vec3 Cross(const Vec3& o) const {
        return Vec3(
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x
        );
    }
    
    float Length() const { return sqrtf(x * x + y * y + z * z); }
    
    Vec3 Normalized() const {
        float len = Length();
        if (len < 1e-8f) return Vec3(0, 1, 0);
        return Vec3(x / len, y / len, z / len);
    }
    
    bool IsFinite() const {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    }
};

struct Triangle {
    Vec3 v0, v1, v2;
    Vec3 normal;
    float area;
    
    bool IsValid() const {
        if (!v0.IsFinite() || !v1.IsFinite() || !v2.IsFinite()) return false;
        if (area < 1e-6f) return false;
        if (!normal.IsFinite()) return false;
        return true;
    }
};

// Calculate triangle area
inline float CalcTriangleArea(const Vec3& a, const Vec3& b, const Vec3& c) {
    Vec3 ab = b - a;
    Vec3 ac = c - a;
    Vec3 cross = ab.Cross(ac);
    return 0.5f * cross.Length();
}

// Calculate triangle normal (safe)
inline Vec3 CalcTriangleNormal(const Vec3& a, const Vec3& b, const Vec3& c) {
    Vec3 ab = b - a;
    Vec3 ac = c - a;
    Vec3 cross = ab.Cross(ac);
    float len = cross.Length();
    if (len < 1e-8f) return Vec3(0, 1, 0); // default up
    return Vec3(cross.x / len, cross.y / len, cross.z / len);
}

// Check if point is on edge of triangle (for T-junction detection)
inline bool IsPointOnEdge(const Vec3& point, const Vec3& edgeStart, const Vec3& edgeEnd, float epsilon = 0.001f) {
    Vec3 edge = edgeEnd - edgeStart;
    Vec3 toPoint = point - edgeStart;
    
    float edgeLen = edge.Length();
    if (edgeLen < 1e-8f) return false;
    
    // Project point onto edge
    float t = toPoint.Dot(edge) / (edgeLen * edgeLen);
    if (t < -epsilon || t > 1.0f + epsilon) return false;
    
    // Check distance from edge
    Vec3 projection = edgeStart + edge * t;
    float dist = (point - projection).Length();
    
    return dist < epsilon;
}

// ═══════════════════════════════════════════════════════════════
// Safe T-Junction Resolution
// ═══════════════════════════════════════════════════════════════

class SafeTJunctionFixer {
public:
    // Fix T-junctions in a triangle list.
    // Returns new triangle list with T-junctions resolved.
    // Skips degenerate triangles instead of creating NaN.
    static std::vector<Triangle> FixTJunctions(const std::vector<Triangle>& triangles) {
        std::vector<Triangle> result;
        result.reserve(triangles.size());
        
        // Phase 1: Remove invalid triangles
        for (const auto& tri : triangles) {
            if (tri.IsValid()) {
                result.push_back(tri);
            }
            // Silently skip degenerate/NaN triangles
        }
        
        // Phase 2: Find T-junctions and subdivide
        // (Simplified - full implementation would need spatial hashing)
        std::vector<Triangle> output;
        output.reserve(result.size());
        
        for (size_t i = 0; i < result.size(); i++) {
            const auto& tri = result[i];
            bool subdivided = false;
            
            // Check against other triangles for T-junctions
            for (size_t j = 0; j < result.size() && !subdivided; j++) {
                if (i == j) continue;
                
                const auto& other = result[j];
                
                // Check if any vertex of 'other' lies on an edge of 'tri'
                if (IsPointOnEdge(other.v0, tri.v0, tri.v1) ||
                    IsPointOnEdge(other.v0, tri.v1, tri.v2) ||
                    IsPointOnEdge(other.v0, tri.v2, tri.v0))
                {
                    // T-junction found - subdivide tri
                    auto subdividedTris = SubdivideAtPoint(tri, other.v0);
                    for (auto& st : subdividedTris) {
                        if (st.IsValid()) {
                            output.push_back(st);
                        }
                    }
                    subdivided = true;
                }
                
                if (IsPointOnEdge(other.v1, tri.v0, tri.v1) ||
                    IsPointOnEdge(other.v1, tri.v1, tri.v2) ||
                    IsPointOnEdge(other.v1, tri.v2, tri.v0))
                {
                    auto subdividedTris = SubdivideAtPoint(tri, other.v1);
                    for (auto& st : subdividedTris) {
                        if (st.IsValid()) {
                            output.push_back(st);
                        }
                    }
                    subdivided = true;
                }
                
                if (IsPointOnEdge(other.v2, tri.v0, tri.v1) ||
                    IsPointOnEdge(other.v2, tri.v1, tri.v2) ||
                    IsPointOnEdge(other.v2, tri.v2, tri.v0))
                {
                    auto subdividedTris = SubdivideAtPoint(tri, other.v2);
                    for (auto& st : subdividedTris) {
                        if (st.IsValid()) {
                            output.push_back(st);
                        }
                    }
                    subdivided = true;
                }
            }
            
            if (!subdivided) {
                output.push_back(tri);
            }
        }
        
        return output;
    }
    
    // Sanitize a triangle: fix NaN normals, calculate area
    static Triangle SanitizeTriangle(Triangle& tri) {
        tri.area = CalcTriangleArea(tri.v0, tri.v1, tri.v2);
        tri.normal = CalcTriangleNormal(tri.v0, tri.v1, tri.v2);
        
        // Ensure all vertices are finite
        if (!tri.v0.IsFinite()) tri.v0 = Vec3(0, 0, 0);
        if (!tri.v1.IsFinite()) tri.v1 = Vec3(0, 0, 0);
        if (!tri.v2.IsFinite()) tri.v2 = Vec3(0, 0, 0);
        if (!tri.normal.IsFinite()) tri.normal = Vec3(0, 1, 0);
        
        return tri;
    }

private:
    // Subdivide a triangle at a point on one of its edges
    static std::vector<Triangle> SubdivideAtPoint(const Triangle& tri, const Vec3& point) {
        std::vector<Triangle> result;
        
        // Find which edge the point is on
        const float eps = 0.001f;
        
        if (IsPointOnEdge(point, tri.v0, tri.v1, eps)) {
            // Edge v0-v1: split into (v0, point, v2) and (point, v1, v2)
            Triangle t1, t2;
            t1.v0 = tri.v0; t1.v1 = point; t1.v2 = tri.v2;
            t2.v0 = point;   t2.v1 = tri.v1; t2.v2 = tri.v2;
            SanitizeTriangle(t1);
            SanitizeTriangle(t2);
            if (t1.IsValid()) result.push_back(t1);
            if (t2.IsValid()) result.push_back(t2);
        }
        else if (IsPointOnEdge(point, tri.v1, tri.v2, eps)) {
            // Edge v1-v2: split into (v0, v1, point) and (v0, point, v2)
            Triangle t1, t2;
            t1.v0 = tri.v0; t1.v1 = tri.v1; t1.v2 = point;
            t2.v0 = tri.v0; t2.v1 = point;   t2.v2 = tri.v2;
            SanitizeTriangle(t1);
            SanitizeTriangle(t2);
            if (t1.IsValid()) result.push_back(t1);
            if (t2.IsValid()) result.push_back(t2);
        }
        else if (IsPointOnEdge(point, tri.v2, tri.v0, eps)) {
            // Edge v2-v0: split into (v0, v1, point) and (point, v1, v2)
            Triangle t1, t2;
            t1.v0 = tri.v0; t1.v1 = tri.v1; t1.v2 = point;
            t2.v0 = point;   t2.v1 = tri.v1; t2.v2 = tri.v2;
            SanitizeTriangle(t1);
            SanitizeTriangle(t2);
            if (t1.IsValid()) result.push_back(t1);
            if (t2.IsValid()) result.push_back(t2);
        }
        else {
            // Point not on any edge - keep original
            Triangle t = tri;
            SanitizeTriangle(t);
            if (t.IsValid()) result.push_back(t);
        }
        
        return result;
    }
};

} // namespace Edith2
