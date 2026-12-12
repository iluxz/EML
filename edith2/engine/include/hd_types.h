// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Core Types
// Reconstructed from haydee.dll RE
// These are the foundational types everything else depends on
// ═══════════════════════════════════════════════════════════════

#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <algorithm>
#include <cstdarg>

// ═══════════════════════════════════════════════════════════════
// Basic Float Types
// ═══════════════════════════════════════════════════════════════

struct HDFloat2 {
    float x, y;
    HDFloat2() : x(0), y(0) {}
    HDFloat2(float x, float y) : x(x), y(y) {}
};

struct HDFloat3 {
    float x, y, z;
    HDFloat3() : x(0), y(0), z(0) {}
    HDFloat3(float x, float y, float z) : x(x), y(y), z(z) {}

    HDFloat3 operator+(const HDFloat3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    HDFloat3 operator-(const HDFloat3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    HDFloat3 operator*(float s) const { return {x * s, y * s, z * s}; }
    HDFloat3 operator*(const HDFloat3& o) const { return {x * o.x, y * o.y, z * o.z}; }

    float Dot(const HDFloat3& o) const { return x * o.x + y * o.y + z * o.z; }
    HDFloat3 Cross(const HDFloat3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float Length() const { return sqrtf(x * x + y * y + z * z); }
    float LengthSq() const { return x * x + y * y + z * z; }
    HDFloat3 Normalized() const {
        float len = Length();
        if (len < 1e-8f) return {0, 1, 0};
        return {x / len, y / len, z / len};
    }
};

// ═══════════════════════════════════════════════════════════════
// Color (RGBA, 0-255)
// ═══════════════════════════════════════════════════════════════

struct HDColor {
    uint8_t r, g, b, a;
    HDColor() : r(255), g(255), b(255), a(255) {}
    HDColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
        : r(r), g(g), b(b), a(a) {}
};

// ═══════════════════════════════════════════════════════════════
// Quaternion
// ═══════════════════════════════════════════════════════════════

struct HDQuat {
    float x, y, z, w;
    HDQuat() : x(0), y(0), z(0), w(1) {}
    HDQuat(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    static HDQuat Identity() { return {0, 0, 0, 1}; }

    HDQuat operator*(const HDQuat& o) const {
        return {
            w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x,
            w * o.z + x * o.y - y * o.x + z * o.w,
            w * o.w - x * o.x - y * o.y - z * o.z
        };
    }

    HDQuat Conjugate() const { return {-x, -y, -z, w}; }

    float Length() const { return sqrtf(x * x + y * y + z * z + w * w); }

    HDQuat Normalized() const {
        float len = Length();
        if (len < 1e-8f) return Identity();
        return {x / len, y / len, z / len, w / len};
    }

    // Convert to matrix (3x3 rotation)
    void ToMatrix3(float m[9]) const {
        float xx = x * x, yy = y * y, zz = z * z;
        float xy = x * y, xz = x * z, yz = y * z;
        float wx = w * x, wy = w * y, wz = w * z;

        m[0] = 1 - 2 * (yy + zz);
        m[1] = 2 * (xy - wz);
        m[2] = 2 * (xz + wy);
        m[3] = 2 * (xy + wz);
        m[4] = 1 - 2 * (xx + zz);
        m[5] = 2 * (yz - wx);
        m[6] = 2 * (xz - wy);
        m[7] = 2 * (yz + wx);
        m[8] = 1 - 2 * (xx + yy);
    }

    // From matrix
    static HDQuat FromMatrix3(const float m[9]) {
        float trace = m[0] + m[4] + m[8];
        HDQuat q;
        if (trace > 0) {
            float s = sqrtf(trace + 1.0f) * 2;
            q.w = 0.25f * s;
            q.x = (m[7] - m[5]) / s;
            q.y = (m[2] - m[6]) / s;
            q.z = (m[3] - m[1]) / s;
        } else if (m[0] > m[4] && m[0] > m[8]) {
            float s = sqrtf(1.0f + m[0] - m[4] - m[8]) * 2;
            q.w = (m[7] - m[5]) / s;
            q.x = 0.25f * s;
            q.y = (m[1] + m[3]) / s;
            q.z = (m[2] + m[6]) / s;
        } else if (m[4] > m[8]) {
            float s = sqrtf(1.0f + m[4] - m[0] - m[8]) * 2;
            q.w = (m[2] - m[6]) / s;
            q.x = (m[1] + m[3]) / s;
            q.y = 0.25f * s;
            q.z = (m[5] + m[7]) / s;
        } else {
            float s = sqrtf(1.0f + m[8] - m[0] - m[4]) * 2;
            q.w = (m[3] - m[1]) / s;
            q.x = (m[2] + m[6]) / s;
            q.y = (m[5] + m[7]) / s;
            q.z = 0.25f * s;
        }
        return q.Normalized();
    }
};

// ═══════════════════════════════════════════════════════════════
// 4x4 Matrix (column-major, OpenGL convention)
// ═══════════════════════════════════════════════════════════════

struct HDMat4 {
    float m[16]; // column-major

    HDMat4() { Identity(); }

    void Identity() {
        memset(m, 0, sizeof(m));
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }

    static HDMat4 MakeIdentity() { HDMat4 r; return r; }

    static HDMat4 MakeTranslation(const HDFloat3& t) {
        HDMat4 r;
        r.m[12] = t.x;
        r.m[13] = t.y;
        r.m[14] = t.z;
        return r;
    }

    static HDMat4 MakeScale(const HDFloat3& s) {
        HDMat4 r;
        r.m[0] = s.x;
        r.m[5] = s.y;
        r.m[10] = s.z;
        return r;
    }

    static HDMat4 MakeRotationX(float angle) {
        HDMat4 r;
        float c = cosf(angle), s = sinf(angle);
        r.m[5] = c; r.m[6] = s;
        r.m[9] = -s; r.m[10] = c;
        return r;
    }

    static HDMat4 MakeRotationY(float angle) {
        HDMat4 r;
        float c = cosf(angle), s = sinf(angle);
        r.m[0] = c; r.m[2] = -s;
        r.m[8] = s; r.m[10] = c;
        return r;
    }

    static HDMat4 MakeRotationZ(float angle) {
        HDMat4 r;
        float c = cosf(angle), s = sinf(angle);
        r.m[0] = c; r.m[1] = s;
        r.m[4] = -s; r.m[5] = c;
        return r;
    }

    static HDMat4 MakePerspective(float fovY, float aspect, float near, float far) {
        HDMat4 r;
        float f = 1.0f / tanf(fovY * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (far + near) / (near - far);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * far * near) / (near - far);
        r.m[15] = 0.0f;
        return r;
    }

    static HDMat4 MakeOrtho(float left, float right, float bottom, float top, float near, float far) {
        HDMat4 r;
        r.m[0] = 2.0f / (right - left);
        r.m[5] = 2.0f / (top - bottom);
        r.m[10] = -2.0f / (far - near);
        r.m[12] = -(right + left) / (right - left);
        r.m[13] = -(top + bottom) / (top - bottom);
        r.m[14] = -(far + near) / (far - near);
        return r;
    }

    static HDMat4 MakeLookAt(const HDFloat3& eye, const HDFloat3& target, const HDFloat3& up) {
        HDFloat3 f = (target - eye).Normalized();
        HDFloat3 s = f.Cross(up).Normalized();
        HDFloat3 u = s.Cross(f);

        HDMat4 r;
        r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
        r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -s.Dot(eye);
        r.m[13] = -u.Dot(eye);
        r.m[14] = f.Dot(eye);
        return r;
    }

    HDMat4 operator*(const HDMat4& o) const {
        HDMat4 r;
        for (int col = 0; col < 4; col++) {
            for (int row = 0; row < 4; row++) {
                r.m[col * 4 + row] =
                    m[0 * 4 + row] * o.m[col * 4 + 0] +
                    m[1 * 4 + row] * o.m[col * 4 + 1] +
                    m[2 * 4 + row] * o.m[col * 4 + 2] +
                    m[3 * 4 + row] * o.m[col * 4 + 3];
            }
        }
        return r;
    }

    HDFloat3 TransformPoint(const HDFloat3& p) const {
        return {
            m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]
        };
    }

    HDFloat3 TransformDirection(const HDFloat3& d) const {
        return {
            m[0] * d.x + m[4] * d.y + m[8] * d.z,
            m[1] * d.x + m[5] * d.y + m[9] * d.z,
            m[2] * d.x + m[6] * d.y + m[10] * d.z
        };
    }

    HDMat4 Inverse() const {
        // General 4x4 inverse
        const float* a = m;
        float inv[16];

        inv[0] = a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] +
                 a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
        inv[4] = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] -
                 a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
        inv[8] = a[4]*a[9]*a[15] - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] +
                 a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
        inv[12] = -a[4]*a[9]*a[14] + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] -
                  a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];
        inv[1] = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] -
                 a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
        inv[5] = a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] +
                 a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
        inv[9] = -a[0]*a[9]*a[15] + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] -
                 a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
        inv[13] = a[0]*a[9]*a[14] - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] +
                  a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];
        inv[2] = a[1]*a[6]*a[15] - a[1]*a[7]*a[14] - a[5]*a[2]*a[15] +
                 a[5]*a[3]*a[14] + a[13]*a[2]*a[7] - a[13]*a[3]*a[6];
        inv[6] = -a[0]*a[6]*a[15] + a[0]*a[7]*a[14] + a[4]*a[2]*a[15] -
                 a[4]*a[3]*a[14] - a[12]*a[2]*a[7] + a[12]*a[3]*a[6];
        inv[10] = a[0]*a[5]*a[15] - a[0]*a[7]*a[13] - a[4]*a[1]*a[15] +
                  a[4]*a[3]*a[13] + a[12]*a[1]*a[7] - a[12]*a[3]*a[5];
        inv[14] = -a[0]*a[5]*a[14] + a[0]*a[6]*a[13] + a[4]*a[1]*a[14] -
                  a[4]*a[2]*a[13] - a[12]*a[1]*a[6] + a[12]*a[2]*a[5];
        inv[3] = -a[1]*a[6]*a[11] + a[1]*a[7]*a[10] + a[5]*a[2]*a[11] -
                 a[5]*a[3]*a[10] - a[9]*a[2]*a[7] + a[9]*a[3]*a[6];
        inv[7] = a[0]*a[6]*a[11] - a[0]*a[7]*a[10] - a[4]*a[2]*a[11] +
                 a[4]*a[3]*a[10] + a[8]*a[2]*a[7] - a[8]*a[3]*a[6];
        inv[11] = -a[0]*a[5]*a[11] + a[0]*a[7]*a[9] + a[4]*a[1]*a[11] -
                  a[4]*a[3]*a[9] - a[8]*a[1]*a[7] + a[8]*a[3]*a[5];
        inv[15] = a[0]*a[5]*a[10] - a[0]*a[6]*a[9] - a[4]*a[1]*a[10] +
                  a[4]*a[2]*a[9] + a[8]*a[1]*a[6] - a[8]*a[2]*a[5];

        float det = a[0]*inv[0] + a[1]*inv[4] + a[2]*inv[8] + a[3]*inv[12];
        if (fabsf(det) < 1e-10f) {
            HDMat4 r;
            return r;
        }
        det = 1.0f / det;

        HDMat4 r;
        for (int i = 0; i < 16; i++) r.m[i] = inv[i] * det;
        return r;
    }

    // Build from position + quaternion (for .edith localx/localy/localz/localw)
    static HDMat4 FromPositionQuat(const HDFloat3& pos, const HDQuat& rot) {
        float r[9];
        rot.ToMatrix3(r);
        HDMat4 mat;
        mat.m[0] = r[0]; mat.m[1] = r[3]; mat.m[2] = r[6];
        mat.m[4] = r[1]; mat.m[5] = r[4]; mat.m[6] = r[7];
        mat.m[8] = r[2]; mat.m[9] = r[5]; mat.m[10] = r[8];
        mat.m[12] = pos.x; mat.m[13] = pos.y; mat.m[14] = pos.z;
        return mat;
    }
};

// ═══════════════════════════════════════════════════════════════
// Plane (for BSP/CSG)
// ═══════════════════════════════════════════════════════════════

struct HDPlane {
    HDFloat3 normal;
    float dist; // distance from origin along normal

    HDPlane() : dist(0) {}
    HDPlane(const HDFloat3& n, float d) : normal(n), dist(d) {}

    // Which side of plane a point is on
    // 0 = on plane, 1 = front, 2 = back
    int Side(const HDFloat3& point, float epsilon = 0.001f) const {
        float d = normal.Dot(point) - dist;
        if (d > epsilon) return 1;
        if (d < -epsilon) return 2;
        return 0;
    }

    // Distance from point to plane
    float Distance(const HDFloat3& point) const {
        return normal.Dot(point) - dist;
    }

    // Split a line segment by this plane
    // Returns the intersection point
    HDFloat3 SplitLine(const HDFloat3& a, const HDFloat3& b) const {
        float da = Distance(a);
        float db = Distance(b);
        float t = da / (da - db);
        return a + (b - a) * t;
    }
};

// ═══════════════════════════════════════════════════════════════
// Bounds (AABB)
// ═══════════════════════════════════════════════════════════════

struct HDBounds {
    HDFloat3 min;
    HDFloat3 max;

    HDBounds() {
        min = {1e30f, 1e30f, 1e30f};
        max = {-1e30f, -1e30f, -1e30f};
    }

    void Expand(const HDFloat3& p) {
        min.x = (std::min)(min.x, p.x);
        min.y = (std::min)(min.y, p.y);
        min.z = (std::min)(min.z, p.z);
        max.x = (std::max)(max.x, p.x);
        max.y = (std::max)(max.y, p.y);
        max.z = (std::max)(max.z, p.z);
    }

    void Expand(const HDBounds& b) {
        Expand(b.min);
        Expand(b.max);
    }

    HDFloat3 Center() const { return (min + max) * 0.5f; }
    HDFloat3 Size() const { return max - min; }
    bool Contains(const HDFloat3& p) const {
        return p.x >= min.x && p.x <= max.x &&
               p.y >= min.y && p.y <= max.y &&
               p.z >= min.z && p.z <= max.z;
    }
};

// ═══════════════════════════════════════════════════════════════
// String types
// ═══════════════════════════════════════════════════════════════

// Narrow string (ANSI)
class HDString {
    std::string data;
public:
    HDString() {}
    HDString(const char* s) : data(s) {}
    HDString(const std::string& s) : data(s) {}

    const char* Str() const { return data.c_str(); }
    int Length() const { return (int)data.size(); }
    bool IsEmpty() const { return data.empty(); }

    bool operator==(const char* o) const { return data == o; }
    bool operator==(const HDString& o) const { return data == o.data; }
    HDString& operator=(const char* s) { data = s; return *this; }
    HDString& operator+=(const char* s) { data += s; return *this; }
    HDString& operator+=(const HDString& s) { data += s.data; return *this; }

    // Find substring
    int Find(const char* s) const {
        auto pos = data.find(s);
        return pos == std::string::npos ? -1 : (int)pos;
    }

    // Substring
    HDString Substr(int start, int len = -1) const {
        if (len < 0) return HDString(data.substr(start));
        return HDString(data.substr(start, len));
    }
};

// Wide string (UTF-16)
class HDWString {
    std::wstring data;
public:
    HDWString() {}
    HDWString(const wchar_t* s) : data(s) {}
    HDWString(const std::wstring& s) : data(s) {}
    HDWString(const char* s) {
        // Simple ASCII -> wide conversion
        while (*s) data += (wchar_t)(unsigned char)*s++;
    }

    const wchar_t* Str() const { return data.c_str(); }
    int Length() const { return (int)data.size(); }
    bool IsEmpty() const { return data.empty(); }

    // Convert to narrow string (simple, ASCII only)
    std::string ToStdString() const {
        std::string r;
        for (wchar_t c : data) r += (char)(c & 0x7F);
        return r;
    }

    // Format like sprintf
    static HDWString Format(const wchar_t* fmt, ...) {
        wchar_t buf[1024];
        va_list args;
        va_start(args, fmt);
        vswprintf_s(buf, fmt, args);
        va_end(args);
        return HDWString(buf);
    }
};

// ═══════════════════════════════════════════════════════════════
// Hash function (for name lookups)
// ═══════════════════════════════════════════════════════════════

inline uint32_t hdHash(const char* str) {
    uint32_t hash = 5381;
    while (*str) {
        hash = ((hash << 5) + hash) + (unsigned char)*str++;
    }
    return hash;
}
