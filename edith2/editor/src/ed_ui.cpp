// ═══════════════════════════════════════════════════════════════
// Haydee Editor - UI Painter Implementation
// Stub implementations for compilation.
// Real OpenGL rendering will be added later.
// ═══════════════════════════════════════════════════════════════

#include "ed_ui.h"

// ═══════════════════════════════════════════════════════════════
// HDUIPainter - stub implementations
// ═══════════════════════════════════════════════════════════════

void HDUIPainter::Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    // TODO: OpenGL glColor4ub(r, g, b, a)
}

void HDUIPainter::Color(uint32_t rgba) {
    // TODO: OpenGL
}

void HDUIPainter::FillRect(int x, int y, int w, int h, uint32_t color) {
    // TODO: OpenGL glBegin(GL_QUADS)
}

void HDUIPainter::WireRect(int x, int y, int w, int h, uint32_t color, int lineWidth) {
    // TODO: OpenGL glBegin(GL_LINE_LOOP)
}

void HDUIPainter::Point(int x, int y, uint32_t color) {
    // TODO: OpenGL glBegin(GL_POINTS)
}

void HDUIPainter::Line(int x1, int y1, int x2, int y2, uint32_t color, int lineWidth) {
    // TODO: OpenGL glBegin(GL_LINES)
}

void HDUIPainter::PaintText(HDFont* font, int x, int y, const char* text, uint32_t color) {
    // TODO: OpenGL text rendering (bitmap font or FreeType)
}

void HDUIPainter::PaintTextEx(HDFont* font, int x, int y, int w, int h,
                               uint32_t flags, const char* text, int len, uint32_t color) {
    // TODO: OpenGL text rendering with alignment
}

void HDUIPainter::TextureRect(int x, int y, int w, int h,
                               void* texture, int tx, int ty, int tw, int th) {
    // TODO: OpenGL texture rendering
}

void HDUIPainter::BeginMode(int mode) {
    // TODO: OpenGL mode setup
}

void HDUIPainter::EndMode() {
    // TODO: OpenGL mode cleanup
}

void HDUIPainter::EnableBlend(bool enable) {
    // TODO: OpenGL glEnable/glDisable(GL_BLEND)
}

void HDUIPainter::EnableSmooth(bool enable) {
    // TODO: OpenGL glEnable/glDisable(GL_LINE_SMOOTH)
}

void HDUIPainter::Push(int x, int y) {
    // TODO: OpenGL glPushMatrix + glTranslatef
}

void HDUIPainter::Push(float radius) {
    // TODO: OpenGL circle push
}

void HDUIPainter::Pop() {
    // TODO: OpenGL glPopMatrix
}

void HDUIPainter::Clear(uint32_t color) {
    // TODO: OpenGL glClear
}

void HDUIPainter::BezierCb(const HDFloat2& p1, const HDFloat2& p2,
                            const HDFloat2& p3, const HDFloat2& p4, float steps) {
    // TODO: OpenGL bezier curve
}

void HDUIPainter::PaintBegin(void* texture1, void* texture2) {
    // TODO: Begin batch rendering
}

void HDUIPainter::PaintEnd() {
    // TODO: End batch rendering
}

// ═══════════════════════════════════════════════════════════════
// HDUIControl - stub implementations
// ═══════════════════════════════════════════════════════════════

void HDUIControl::CaptureCursor() {
    // TODO: SetCapture(GetActiveWindow())
}

void HDUIControl::ReleaseCursor() {
    // TODO: ReleaseCapture()
}
