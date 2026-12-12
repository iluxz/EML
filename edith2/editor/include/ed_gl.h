// ═══════════════════════════════════════════════════════════════
// Haydee Editor - OpenGL Renderer
// Reconstructed from haydee.dll RE (OpenGL 3.3 core)
//
// Replaces HDUIPainter stubs with real OpenGL rendering.
// Also handles 3D viewport rendering.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include <windows.h>
#include <windowsx.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include "hd_types.h"
#include <string>
#include <vector>

// GL_TEXTURE0 (not in older GL.h)
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

// ═══════════════════════════════════════════════════════════════
// OpenGL function loading (for functions not in GL.h)
// ═══════════════════════════════════════════════════════════════

// Basic OpenGL functions we need
// (These are in the standard GL library on Windows)

// ═══════════════════════════════════════════════════════════════
// HDGLContext - OpenGL rendering context
// ═══════════════════════════════════════════════════════════════

class HDGLContext {
public:
    HDC hdc = nullptr;
    HGLRC hglrc = nullptr;
    HWND hwnd = nullptr;
    int width = 0;
    int height = 0;

    HDGLContext() {}
    ~HDGLContext() { Destroy(); }

    bool Create(HWND window, int w, int h) {
        hwnd = window;
        width = w;
        height = h;

        hdc = GetDC(hwnd);
        if (!hdc) return false;

        // Set pixel format
        PIXELFORMATDESCRIPTOR pfd = {};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;
        pfd.cDepthBits = 24;
        pfd.cStencilBits = 8;
        pfd.iLayerType = PFD_MAIN_PLANE;

        int pixelFormat = ChoosePixelFormat(hdc, &pfd);
        if (!pixelFormat) return false;
        if (!SetPixelFormat(hdc, pixelFormat, &pfd)) return false;

        // Create context
        hglrc = wglCreateContext(hdc);
        if (!hglrc) return false;
        if (!wglMakeCurrent(hdc, hglrc)) return false;

        // Enable depth test
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);

        return true;
    }

    void Destroy() {
        if (hglrc) {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(hglrc);
            hglrc = nullptr;
        }
        if (hdc && hwnd) {
            ReleaseDC(hwnd, hdc);
            hdc = nullptr;
        }
    }

    void Resize(int w, int h) {
        width = w;
        height = h;
        glViewport(0, 0, w, h);
    }

    void SwapBuffers() {
        ::SwapBuffers(hdc);
    }

    void BeginFrame(float r, float g, float b) {
        glClearColor(r, g, b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void EndFrame() {
        SwapBuffers();
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIPainter - OpenGL implementation
// ═══════════════════════════════════════════════════════════════

// 2D orthographic projection for UI
inline void SetupUIProjection(int screenWidth, int screenHeight) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, screenWidth, screenHeight, 0); // top-left origin
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

inline void Setup3DProjection(float fov, float aspect, float nearPlane, float farPlane) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, aspect, nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Convert ARGB uint32 to OpenGL color
inline void SetGLColor(uint32_t color) {
    float r = ((color >> 24) & 0xFF) / 255.0f;
    float g = ((color >> 16) & 0xFF) / 255.0f;
    float b = ((color >> 8) & 0xFF) / 255.0f;
    float a = (color & 0xFF) / 255.0f;
    glColor4f(r, g, b, a);
}

// ═══════════════════════════════════════════════════════════════
// HDRenderMesh - mesh rendering
// ═══════════════════════════════════════════════════════════════

class HDRenderMesh {
public:
    std::vector<float> vertexData;    // interleaved: pos3 + norm3 + uv2
    std::vector<uint32_t> indexData;
    int indexCount = 0;

    HDRenderMesh() {}
    ~HDRenderMesh() {}

    void Create(const float* vertices, int vertexCount,
                const uint32_t* indices, int idxCount)
    {
        vertexData.assign(vertices, vertices + vertexCount * 8);
        indexData.assign(indices, indices + idxCount);
        indexCount = idxCount;
    }

    void Render() {
        if (indexCount == 0 || vertexData.empty()) return;

        // Legacy OpenGL immediate mode rendering
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < indexCount; i++) {
            uint32_t idx = indexData[i];
            const float* v = &vertexData[idx * 8];

            // Position
            glTexCoord2f(v[6], v[7]);  // UV
            glNormal3f(v[3], v[4], v[5]); // Normal
            glVertex3f(v[0], v[1], v[2]); // Position
        }
        glEnd();
    }

    void Destroy() {
        vertexData.clear();
        indexData.clear();
        indexCount = 0;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDGLTexture - texture wrapper
// ═══════════════════════════════════════════════════════════════

class HDGLTexture {
public:
    GLuint id = 0;
    int width = 0, height = 0;

    HDGLTexture() {}
    ~HDGLTexture() { Destroy(); }

    void Create(int w, int h, const void* data) {
        width = w;
        height = h;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }

    void Bind(int unit = 0) {
        glBindTexture(GL_TEXTURE_2D, id);
    }

    void Destroy() {
        if (id) glDeleteTextures(1, &id);
        id = 0;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDRenderGizmo - editor gizmo rendering (3D)
// ═══════════════════════════════════════════════════════════════

class HDRenderGizmo {
public:
    // Gizmo types
    enum Type {
        GIZMO_TRANSLATE = 0,
        GIZMO_ROTATE = 1,
        GIZMO_SCALE = 2,
    };

    Type type = GIZMO_TRANSLATE;
    HDFloat3 position = {0, 0, 0};
    float scale = 1.0f;
    uint32_t color = 0xFFFFFFFF;
    float lineWidth = 2.0f;
    float pointSize = 8.0f;

    void Begin(Type t) { type = t; }
    void End() {}

    void Vertex(const HDFloat3& v) {
        glVertex3f(v.x, v.y, v.z);
    }

    void Vertex(float x, float y, float z) {
        glVertex3f(x, y, z);
    }

    void Normal(const HDFloat3& n) {
        glNormal3f(n.x, n.y, n.z);
    }

    void Normal(float x, float y, float z) {
        glNormal3f(x, y, z);
    }

    void TexCoord(float u, float v) {
        glTexCoord2f(u, v);
    }

    void Tangent(float x, float y, float z) {}
    void Binormal(float x, float y, float z) {}
    void Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        glColor4ub(r, g, b, a);
    }
    void Color(float r, float g, float b, float a) {
        glColor4f(r, g, b, a);
    }

    void Id(uint32_t id) {}
    void LineWidth(float w) { lineWidth = w; glLineWidth(w); }
    void PointSize(float s) { pointSize = s; glPointSize(s); }

    // Render translate gizmo (3 colored arrows)
    void RenderTranslate(const HDFloat3& pos, float size) {
        glLineWidth(3.0f);

        // X axis (red)
        glColor3f(1, 0, 0);
        glBegin(GL_LINES);
        glVertex3f(pos.x, pos.y, pos.z);
        glVertex3f(pos.x + size, pos.y, pos.z);
        glEnd();

        // Y axis (green)
        glColor3f(0, 1, 0);
        glBegin(GL_LINES);
        glVertex3f(pos.x, pos.y, pos.z);
        glVertex3f(pos.x, pos.y + size, pos.z);
        glEnd();

        // Z axis (blue)
        glColor3f(0, 0, 1);
        glBegin(GL_LINES);
        glVertex3f(pos.x, pos.y, pos.z);
        glVertex3f(pos.x, pos.y, pos.z + size);
        glEnd();

        glLineWidth(1.0f);
    }

    // Render rotate gizmo (3 colored circles)
    void RenderRotate(const HDFloat3& pos, float radius) {
        glLineWidth(2.0f);

        // X circle (red)
        glColor3f(1, 0, 0);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 32; i++) {
            float angle = (float)i / 32.0f * 2.0f * 3.14159f;
            glVertex3f(pos.x, pos.y + cosf(angle) * radius, pos.z + sinf(angle) * radius);
        }
        glEnd();

        // Y circle (green)
        glColor3f(0, 1, 0);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 32; i++) {
            float angle = (float)i / 32.0f * 2.0f * 3.14159f;
            glVertex3f(pos.x + cosf(angle) * radius, pos.y, pos.z + sinf(angle) * radius);
        }
        glEnd();

        // Z circle (blue)
        glColor3f(0, 0, 1);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 32; i++) {
            float angle = (float)i / 32.0f * 2.0f * 3.14159f;
            glVertex3f(pos.x + cosf(angle) * radius, pos.y + sinf(angle) * radius, pos.z);
        }
        glEnd();

        glLineWidth(1.0f);
    }

    // Render selection box
    void RenderSelectionBox(const HDBounds& bounds, uint32_t color) {
        glLineWidth(1.0f);
        SetGLColor(color);

        HDFloat3 mn = bounds.min;
        HDFloat3 mx = bounds.max;

        glBegin(GL_LINES);
        // Bottom face
        glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mn.z);
        glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mx.z);
        glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mx.z);
        glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mn.z);
        // Top face
        glVertex3f(mn.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
        glVertex3f(mx.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mx.z);
        glVertex3f(mx.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
        glVertex3f(mn.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mn.z);
        // Vertical edges
        glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mn.x, mx.y, mn.z);
        glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
        glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mx.x, mx.y, mx.z);
        glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
        glEnd();
    }
};

// ═══════════════════════════════════════════════════════════════
// HDRenderLight - light rendering helper
// ═══════════════════════════════════════════════════════════════

class HDRenderLight {
public:
    // Setup basic lighting
    static void SetupDefaultLighting() {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // Light 0 (main directional)
        GLfloat lightPos[] = {0.5f, 1.0f, 0.3f, 0.0f};
        GLfloat lightDiffuse[] = {1.0f, 1.0f, 0.95f, 1.0f};
        GLfloat lightAmbient[] = {0.3f, 0.3f, 0.35f, 1.0f};

        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
        glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    }

    // Disable lighting (for UI)
    static void DisableLighting() {
        glDisable(GL_LIGHTING);
    }

    // Enable lighting (for 3D)
    static void EnableLighting() {
        glEnable(GL_LIGHTING);
    }
};

// ═══════════════════════════════════════════════════════════════
// Global renderer instance
// ═══════════════════════════════════════════════════════════════

inline HDGLContext* hdGLContext = nullptr;

inline bool hdRenderInit() {
    // OpenGL context created by window
    return true;
}

inline void hdRenderDestroy() {
    // Cleanup
}

inline void hdRenderMesh(HDRenderMesh* mesh, uint32_t count) {
    if (mesh) mesh->Render();
}

inline void hdRenderColor(uint8_t r, uint8_t g, uint8_t b) {
    glColor3ub(r, g, b);
}

inline void hdRenderColor(uint32_t rgba) {
    SetGLColor(rgba);
}

inline void hdRenderColorBack(uint8_t r, uint8_t g, uint8_t b) {
    // Backface color
    glColor3ub(r, g, b);
}

inline void hdRenderLightUp() {
    // "Light up" mode - disable lighting for flat shading
    glDisable(GL_LIGHTING);
}

inline void hdRenderSSAO(float a, float b) {
    // SSAO stub
}

inline void hdRenderGizmo(int type, HDRenderGizmo* gizmo, uint32_t count) {
    if (gizmo) gizmo->RenderTranslate({0, 0, 0}, 1.0f);
}

inline void hdRenderLocal(const HDMat4& matrix) {
    glPushMatrix();
    glMultMatrixf(matrix.m);
}

inline void hdRenderIdentity() {
    glLoadIdentity();
}

inline void hdRenderOutlineBlocked(uint32_t id) {
    // Outline for blocked objects
}

inline void hdRenderOutlineColor(uint8_t r, uint8_t g, uint8_t b) {
    // Outline color
}

inline void hdRenderSprite(const HDFloat3& pos, float size, void* texture, uint32_t flags) {
    // Sprite rendering
}
