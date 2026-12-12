// ═══════════════════════════════════════════════════════════════
// Haydee Editor - UI Framework
// Reconstructed from edith.exe RE
//
// This is the custom UI toolkit used by Edith.
// All rendering goes through OpenGL via HDUIPainter.
// Must look identical to original Edith.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include <string>
#include <vector>
#include <functional>
#include <memory>

// ═══════════════════════════════════════════════════════════════
// Forward declarations
// ═══════════════════════════════════════════════════════════════

class HDUIWidget;
class HDUIControl;
class HDUIPainter;
class HDFont;

// ═══════════════════════════════════════════════════════════════
// Callback types
// ═══════════════════════════════════════════════════════════════

using HDOnVoid = std::function<void()>;
using HDOnBool = std::function<void(bool)>;
using HDOnInt = std::function<void(int)>;
using HDOnFloat = std::function<void(float)>;
using HDOnFloat2 = std::function<void(const HDFloat2&)>;
using HDOnFloat3 = std::function<void(const HDFloat3&)>;
using HDOnWString = std::function<void(const std::wstring&)>;
using HDOnPtr = std::function<void(void*)>;

// ═══════════════════════════════════════════════════════════════
// Mouse/Key messages
// ═══════════════════════════════════════════════════════════════

enum HDMouseButton {
    HD_MOUSE_LEFT = 0,
    HD_MOUSE_RIGHT = 1,
    HD_MOUSE_MIDDLE = 2,
};

enum HDKey {
    HD_KEY_ESCAPE = 0x1B,
    HD_KEY_RETURN = 0x0D,
    HD_KEY_TAB = 0x09,
    HD_KEY_BACKSPACE = 0x08,
    HD_KEY_DELETE = 0x2E,
    HD_KEY_LEFT = 0x25,
    HD_KEY_UP = 0x26,
    HD_KEY_RIGHT = 0x27,
    HD_KEY_DOWN = 0x28,
    HD_KEY_HOME = 0x24,
    HD_KEY_END = 0x23,
    HD_KEY_PRIOR = 0x21, // Page Up
    HD_KEY_NEXT = 0x22,  // Page Down
    HD_KEY_INSERT = 0x2D,
    HD_KEY_SPACE = 0x20,
};

// ═══════════════════════════════════════════════════════════════
// HDFont - font rendering
// ═══════════════════════════════════════════════════════════════

class HDFont {
public:
    int height = 12;
    std::string name = "Arial";

    HDFont() {}
    HDFont(int height, const std::string& name) : height(height), name(name) {}

    int GetHeight() const { return height; }
    int GetWidth(const std::string& text) const {
        // Simple monospace approximation
        return (int)text.size() * (height / 2);
    }
    int GetWidth(const std::wstring& text) const {
        return (int)text.size() * (height / 2);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIPainter - 2D rendering (OpenGL immediate mode)
// ═══════════════════════════════════════════════════════════════

class HDUIPainter {
public:
    // Color (0-255 RGBA)
    static void Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    static void Color(uint32_t rgba);

    // Primitives
    static void FillRect(int x, int y, int w, int h, uint32_t color);
    static void WireRect(int x, int y, int w, int h, uint32_t color, int lineWidth = 1);
    static void Point(int x, int y, uint32_t color);
    static void Line(int x1, int y1, int x2, int y2, uint32_t color, int lineWidth = 1);

    // Text
    static void PaintText(HDFont* font, int x, int y, const char* text, uint32_t color);
    static void PaintTextEx(HDFont* font, int x, int y, int w, int h,
                            uint32_t flags, const char* text, int len, uint32_t color);

    // Texture
    static void TextureRect(int x, int y, int w, int h,
                            void* texture, int tx, int ty, int tw, int th);

    // Modes
    static void BeginMode(int mode);
    static void EndMode();

    // State
    static void EnableBlend(bool enable);
    static void EnableSmooth(bool enable);
    static void Push(int x, int y);
    static void Push(float radius);
    static void Pop();
    static void Clear(uint32_t color);

    // Bezier
    static void BezierCb(const HDFloat2& p1, const HDFloat2& p2,
                         const HDFloat2& p3, const HDFloat2& p4, float steps);

    // Begin/End batch
    static void PaintBegin(void* texture1 = nullptr, void* texture2 = nullptr);
    static void PaintEnd();
};

// ═══════════════════════════════════════════════════════════════
// HDUIWidget - base widget (rectangle in UI space)
// ═══════════════════════════════════════════════════════════════

class HDUIWidget {
public:
    int x = 0, y = 0;
    int width = 100, height = 20;
    bool visible = true;
    bool enabled = true;
    HDUIWidget* parent = nullptr;

    virtual ~HDUIWidget() {}

    virtual void OnPaint() {}
    virtual void OnSize(int w, int h) {}
    virtual void OnPos(int x, int y) {}
    virtual void OnMessage(int msg, void* data) {}
    virtual void OnKeyDown(int key) {}
    virtual void OnKeyUp(int key) {}
    virtual void OnCursorDown(int button, int x, int y) {}
    virtual void OnCursorUp(int button, int x, int y) {}
    virtual void OnCursorMove(int x, int y) {}
    virtual void OnCursorEnter() {}
    virtual void OnCursorLeave() {}
    virtual void OnCursorDblClick(int button, int x, int y) {}
    virtual void OnCursorScroll(int x, int y, int delta) {}
    virtual void OnCacheBegin() {}
    virtual void OnCacheEnd() {}
    virtual void OnResize() {}

    bool ContainsPoint(int px, int py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIControl - base interactive control
// ═══════════════════════════════════════════════════════════════

class HDUIControl : public HDUIWidget {
public:
    std::vector<HDUIWidget*> children;
    uint32_t flags = 0;
    std::string text;

    virtual ~HDUIControl() {
        for (auto* child : children) delete child;
    }

    // Child management
    void AddChild(HDUIWidget* child) {
        if (child) {
            child->parent = this;
            children.push_back(child);
        }
    }

    void RemoveChild(HDUIWidget* child) {
        auto it = std::find(children.begin(), children.end(), child);
        if (it != children.end()) {
            (*it)->parent = nullptr;
            children.erase(it);
        }
    }

    // Find child at position
    HDUIWidget* HitTest(int px, int py) const {
        for (auto it = children.rbegin(); it != children.rend(); ++it) {
            if ((*it)->visible && (*it)->ContainsPoint(px, py)) {
                return *it;
            }
        }
        return ContainsPoint(px, py) ? const_cast<HDUIControl*>(this) : nullptr;
    }

    // Repaint
    void Repaint() {
        // Trigger redraw (in real impl, invalidates region)
    }

    void Close() {
        auto* p = dynamic_cast<HDUIControl*>(parent);
        if (p) p->RemoveChild(this);
        delete this;
    }

    void SetFlags(uint32_t f) { flags = f; }
    void SetText(const std::string& t) { text = t; Repaint(); }
    void SetSize(int w, int h) { width = w; height = h; OnResize(); }
    void SetPos(int px, int py) { x = px; y = py; }

    // Cursor capture
    void CaptureCursor();
    void ReleaseCursor();
};

// ═══════════════════════════════════════════════════════════════
// HDUIHeader - header bar with buttons
// ═══════════════════════════════════════════════════════════════

class HDUIHeader : public HDUIControl {
public:
    HDFont* font = nullptr;

    HDUIHeader(HDUIWidget* parent, const std::string& text, HDFont* font)
        : font(font) {
        this->text = text;
        SetSize(100, 24);
    }

    HDUIWidget* AddButton() {
        auto* btn = new HDUIControl();
        btn->SetSize(20, 20);
        AddChild(btn);
        return btn;
    }

    void OnPaint() override {
        HDUIPainter::FillRect(x, y, width, height, 0x333333FF);
        if (font) {
            HDUIPainter::PaintText(font, x + 5, y + 5, text.c_str(), 0xFFFFFFFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIBaseButton - clickable button
// ═══════════════════════════════════════════════════════════════

class HDUIBaseButton : public HDUIControl {
public:
    HDOnVoid onClick;
    bool checked = false;
    bool hovered = false;
    bool pressed = false;

    HDUIBaseButton(HDUIWidget* parent, const std::string& text, HDOnVoid callback)
        : onClick(callback) {
        this->text = text;
        SetSize(80, 24);
    }

    void OnCursorEnter() override { hovered = true; Repaint(); }
    void OnCursorLeave() override { hovered = false; pressed = false; Repaint(); }

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && enabled) {
            pressed = true;
            Repaint();
        }
    }

    void OnCursorUp(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && pressed && enabled) {
            pressed = false;
            if (ContainsPoint(px, py) && onClick) {
                onClick();
            }
            Repaint();
        }
    }

    void SetCheck(bool c) { checked = c; Repaint(); }

    void OnPaint() override {
        uint32_t bg = 0x444444FF;
        if (pressed) bg = 0x666666FF;
        else if (hovered) bg = 0x555555FF;
        if (!enabled) bg = 0x333333FF;
        if (checked) bg = 0x5555AAFF;

        HDUIPainter::FillRect(x, y, width, height, bg);
        HDUIPainter::WireRect(x, y, width, height, 0x666666FF);

        if (font) {
            HDUIPainter::PaintText(font, x + 5, y + 5, text.c_str(), 0xFFFFFFFF);
        }
    }

private:
    HDFont* font = nullptr;
};

// ═══════════════════════════════════════════════════════════════
// HDUIButton - standard button
// ═══════════════════════════════════════════════════════════════

class HDUIButton : public HDUIBaseButton {
public:
    HDUIButton(HDUIWidget* parent, const std::string& text, HDOnVoid callback)
        : HDUIBaseButton(parent, text, callback) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUITextButton - text-only button
// ═══════════════════════════════════════════════════════════════

class HDUITextButton : public HDUIBaseButton {
public:
    HDFont* font = nullptr;

    HDUITextButton(HDUIWidget* parent, const std::string& text,
                   HDFont* font, HDOnVoid callback)
        : HDUIBaseButton(parent, text, callback), font(font) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIEdit - single-line text input
// ═══════════════════════════════════════════════════════════════

class HDUIEdit : public HDUIControl {
public:
    HDOnWString onTextChanged;
    HDOnVoid onEnter;
    HDOnVoid onEscape;
    bool focused = false;
    int cursorPos = 0;
    int scrollOffset = 0;

    HDFont* font = nullptr;

    HDUIEdit(HDUIWidget* parent, HDFont* font) : font(font) {
        SetSize(120, 20);
    }

    void OnKeyDown(int key) override {
        switch (key) {
            case HD_KEY_RETURN:
                if (onEnter) onEnter();
                break;
            case HD_KEY_ESCAPE:
                if (onEscape) onEscape();
                break;
            case HD_KEY_BACKSPACE:
                if (cursorPos > 0 && !text.empty()) {
                    text.erase(cursorPos - 1, 1);
                    cursorPos--;
                    if (onTextChanged) onTextChanged(std::wstring(text.begin(), text.end()));
                }
                break;
            case HD_KEY_DELETE:
                if (cursorPos < (int)text.size()) {
                    text.erase(cursorPos, 1);
                    if (onTextChanged) onTextChanged(std::wstring(text.begin(), text.end()));
                }
                break;
            case HD_KEY_LEFT:
                if (cursorPos > 0) cursorPos--;
                break;
            case HD_KEY_RIGHT:
                if (cursorPos < (int)text.size()) cursorPos++;
                break;
            case HD_KEY_HOME:
                cursorPos = 0;
                break;
            case HD_KEY_END:
                cursorPos = (int)text.size();
                break;
            default:
                // Character input would be handled via OnText
                break;
        }
        Repaint();
    }

    void OnText(const std::string& newText) {
        text.insert(cursorPos, newText);
        cursorPos += (int)newText.size();
        if (onTextChanged) onTextChanged(std::wstring(text.begin(), text.end()));
        Repaint();
    }

    void OnCursorDown(int button, int px, int py) override {
        focused = true;
        cursorPos = (int)text.size();
        Repaint();
    }

    void OnPaint() override {
        uint32_t bg = focused ? 0x222222FF : 0x1A1A1AFF;
        HDUIPainter::FillRect(x, y, width, height, bg);
        HDUIPainter::WireRect(x, y, width, height, focused ? 0x888888FF : 0x444444FF);

        if (font) {
            HDUIPainter::PaintText(font, x + 4, y + 4, text.c_str(), 0xFFFFFFFF);

            // Cursor
            if (focused) {
                int cursorX = x + 4 + font->GetWidth(text.substr(0, cursorPos));
                HDUIPainter::FillRect(cursorX, y + 3, 1, height - 6, 0xFFFFFFFF);
            }
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIWEdit - wide (UTF-16) text input
// ═══════════════════════════════════════════════════════════════

class HDUIWEdit : public HDUIEdit {
public:
    std::wstring wtext;

    HDUIWEdit(HDUIWidget* parent, HDFont* font) : HDUIEdit(parent, font) {}

    void OnTextChanged(const std::wstring& newText) {
        wtext = newText;
        if (onTextChanged) onTextChanged(newText);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIStatic - non-interactive text label
// ═══════════════════════════════════════════════════════════════

class HDUIStatic : public HDUIControl {
public:
    HDFont* font = nullptr;
    uint32_t textColor = 0xFFFFFFFF;
    uint32_t flags = 0;

    HDUIStatic(HDUIWidget* parent, const std::string& text,
               HDFont* font, uint32_t flags = 0)
        : font(font), flags(flags) {
        this->text = text;
        SetSize(font ? font->GetWidth(text) + 10 : 100, font ? font->GetHeight() + 6 : 20);
    }

    void OnPaint() override {
        if (font) {
            HDUIPainter::PaintText(font, x + 2, y + 2, text.c_str(), textColor);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUICaption - caption/label
// ═══════════════════════════════════════════════════════════════

class HDUICaption : public HDUIStatic {
public:
    HDUICaption(HDUIWidget* parent, const std::string& text,
                HDFont* font, uint32_t flags = 0)
        : HDUIStatic(parent, text, font, flags) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIBoolBox - boolean checkbox
// ═══════════════════════════════════════════════════════════════

class HDUIBoolBox : public HDUIControl {
public:
    HDOnBool onValueChanged;
    bool value = false;
    HDFont* font = nullptr;

    HDUIBoolBox(HDUIWidget* parent, bool initial, HDOnBool callback, HDFont* font)
        : value(initial), onValueChanged(callback), font(font) {
        SetSize(100, 20);
    }

    void SetValue(bool v) { value = v; Repaint(); }

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && enabled) {
            value = !value;
            if (onValueChanged) onValueChanged(value);
            Repaint();
        }
    }

    void OnPaint() override {
        // Checkbox square
        HDUIPainter::FillRect(x, y, 16, 16, 0x222222FF);
        HDUIPainter::WireRect(x, y, 16, 16, 0x888888FF);

        // Check mark
        if (value) {
            HDUIPainter::FillRect(x + 3, y + 3, 10, 10, 0x44FF44FF);
        }

        // Label
        if (font) {
            HDUIPainter::PaintText(font, x + 22, y + 2, text.c_str(), 0xFFFFFFFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIFloatBox - float input with spin buttons
// ═══════════════════════════════════════════════════════════════

class HDUIFloatBox : public HDUIControl {
public:
    HDOnFloat onValueChanged;
    float value = 0.0f;
    float minValue = -1e6f;
    float maxValue = 1e6f;
    float step = 1.0f;
    bool focused = false;
    bool spinUp = false;
    bool spinDown = false;
    HDFont* font = nullptr;

    HDUIFloatBox(HDUIWidget* parent, float initial, HDOnFloat callback, HDFont* font)
        : value(initial), onValueChanged(callback), font(font) {
        SetSize(120, 20);
    }

    void SetValue(float v) {
        value = (std::max)(minValue, (std::min)(maxValue, v));
        if (onValueChanged) onValueChanged(value);
        Repaint();
    }

    void OnCursorDown(int button, int px, int py) override {
        if (button != HD_MOUSE_LEFT) return;

        // Check spin buttons
        if (px >= x + width - 18 && px < x + width - 9 && py >= y && py < y + height / 2) {
            spinUp = true;
            SetValue(value + step);
        } else if (px >= x + width - 18 && px < x + width - 9 && py >= y + height / 2) {
            spinDown = true;
            SetValue(value - step);
        } else {
            focused = true;
        }
        Repaint();
    }

    void OnCursorUp(int button, int px, int py) override {
        spinUp = false;
        spinDown = false;
        Repaint();
    }

    void OnPaint() override {
        uint32_t bg = focused ? 0x222222FF : 0x1A1A1AFF;
        HDUIPainter::FillRect(x, y, width, height, bg);
        HDUIPainter::WireRect(x, y, width, height, focused ? 0x888888FF : 0x444444FF);

        // Value text
        if (font) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.4g", value);
            HDUIPainter::PaintText(font, x + 4, y + 4, buf, 0xFFFFFFFF);
        }

        // Spin buttons
        HDUIPainter::FillRect(x + width - 18, y, 18, height / 2,
                             spinUp ? 0x666666FF : 0x444444FF);
        HDUIPainter::FillRect(x + width - 18, y + height / 2, 18, height / 2,
                             spinDown ? 0x666666FF : 0x444444FF);

        // Arrows
        if (font) {
            HDUIPainter::PaintText(font, x + width - 13, y + 1, "^", 0xFFFFFFFF);
            HDUIPainter::PaintText(font, x + width - 13, y + height / 2 + 1, "v", 0xFFFFFFFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIEnumBox - dropdown enum selector
// ═══════════════════════════════════════════════════════════════

struct HDUIEnum {
    std::vector<std::string> items;
    int selected = 0;
};

class HDUIEnumBox : public HDUIControl {
public:
    HDOnInt onValueChanged;
    HDUIEnum* enumData = nullptr;
    HDFont* font = nullptr;
    bool expanded = false;

    HDUIEnumBox(HDUIWidget* parent, HDUIEnum* data, HDOnInt callback, HDFont* font)
        : enumData(data), onValueChanged(callback), font(font) {
        SetSize(120, 20);
    }

    void SetValue(int v) {
        if (enumData && v >= 0 && v < (int)enumData->items.size()) {
            enumData->selected = v;
            if (onValueChanged) onValueChanged(v);
            Repaint();
        }
    }

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && enumData) {
            expanded = !expanded;
            Repaint();
        }
    }

    void OnPaint() override {
        HDUIPainter::FillRect(x, y, width, height, 0x1A1A1AFF);
        HDUIPainter::WireRect(x, y, width, height, 0x444444FF);

        if (font && enumData && enumData->selected < (int)enumData->items.size()) {
            HDUIPainter::PaintText(font, x + 4, y + 4,
                                  enumData->items[enumData->selected].c_str(), 0xFFFFFFFF);
        }

        // Dropdown arrow
        if (font) {
            HDUIPainter::PaintText(font, x + width - 14, y + 4, "v", 0x888888FF);
        }

        // Expanded list
        if (expanded && enumData) {
            int itemHeight = font ? font->GetHeight() + 4 : 18;
            int listHeight = itemHeight * (int)enumData->items.size();
            HDUIPainter::FillRect(x, y + height, width, listHeight, 0x222222FF);

            for (int i = 0; i < (int)enumData->items.size(); i++) {
                uint32_t bg = (i == enumData->selected) ? 0x4444AAFF : 0x222222FF;
                HDUIPainter::FillRect(x, y + height + i * itemHeight, width, itemHeight, bg);
                if (font) {
                    HDUIPainter::PaintText(font, x + 4, y + height + i * itemHeight + 2,
                                          enumData->items[i].c_str(), 0xFFFFFFFF);
                }
            }
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIComboBox - combo box (dropdown + edit)
// ═══════════════════════════════════════════════════════════════

class HDUIComboBox : public HDUIControl {
public:
    HDOnWString onChanged;
    std::vector<std::string> items;
    int selectedIndex = -1;
    bool expanded = false;
    HDFont* font = nullptr;

    HDUIComboBox(HDUIWidget* parent, HDFont* font) : font(font) {
        SetSize(120, 20);
    }

    void AddItem(const std::string& item) {
        items.push_back(item);
    }

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT) {
            expanded = !expanded;
            Repaint();
        }
    }

    void OnPaint() override {
        HDUIPainter::FillRect(x, y, width, height, 0x1A1A1AFF);
        HDUIPainter::WireRect(x, y, width, height, 0x444444FF);

        if (font && selectedIndex >= 0 && selectedIndex < (int)items.size()) {
            HDUIPainter::PaintText(font, x + 4, y + 4,
                                  items[selectedIndex].c_str(), 0xFFFFFFFF);
        }

        if (font) {
            HDUIPainter::PaintText(font, x + width - 14, y + 4, "v", 0x888888FF);
        }

        if (expanded) {
            int itemHeight = font ? font->GetHeight() + 4 : 18;
            int listHeight = itemHeight * (int)items.size();
            HDUIPainter::FillRect(x, y + height, width, listHeight, 0x222222FF);

            for (int i = 0; i < (int)items.size(); i++) {
                uint32_t bg = (i == selectedIndex) ? 0x4444AAFF : 0x222222FF;
                HDUIPainter::FillRect(x, y + height + i * itemHeight, width, itemHeight, bg);
                if (font) {
                    HDUIPainter::PaintText(font, x + 4, y + height + i * itemHeight + 2,
                                          items[i].c_str(), 0xFFFFFFFF);
                }
            }
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIColorBox - color picker preview
// ═══════════════════════════════════════════════════════════════

class HDUIColorBox : public HDUIControl {
public:
    HDColor color;
    HDFont* font = nullptr;

    HDUIColorBox(HDUIWidget* parent, HDColor initial, HDFont* font)
        : color(initial), font(font) {
        SetSize(60, 20);
    }

    void OnPaint() override {
        uint32_t c = (color.r << 24) | (color.g << 16) | (color.b << 8) | color.a;
        HDUIPainter::FillRect(x, y, width, height, c);
        HDUIPainter::WireRect(x, y, width, height, 0x888888FF);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIListItem - list item
// ═══════════════════════════════════════════════════════════════

class HDUIListItem {
public:
    std::string text;
    int id = 0;
    bool selected = false;
    bool hovered = false;
    uint32_t data = 0;

    HDUIListItem() {}
    HDUIListItem(const std::string& text, int id = 0) : text(text), id(id) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIList - scrollable list
// ═══════════════════════════════════════════════════════════════

class HDUIList : public HDUIControl {
public:
    std::vector<HDUIListItem> items;
    int scrollOffset = 0;
    int itemHeight = 20;
    int selectedIndex = -1;
    HDFont* font = nullptr;

    HDOnInt onItemSelected;
    HDOnInt onItemDblClicked;
    HDOnVoid onClear;

    HDUIList(HDUIWidget* parent, HDFont* font) : font(font) {
        SetSize(150, 200);
    }

    void Clear() {
        items.clear();
        selectedIndex = -1;
        if (onClear) onClear();
        Repaint();
    }

    void AddItem(const std::string& text, int id = -1) {
        items.push_back(HDUIListItem(text, id < 0 ? (int)items.size() : id));
        Repaint();
    }

    void OnCursorDown(int button, int px, int py) override {
        if (button != HD_MOUSE_LEFT) return;

        int itemIdx = (py - y + scrollOffset) / itemHeight;
        if (itemIdx >= 0 && itemIdx < (int)items.size()) {
            selectedIndex = itemIdx;
            if (onItemSelected) onItemSelected(items[itemIdx].id);
            Repaint();
        }
    }

    void OnCursorDblClick(int button, int px, int py) override {
        int itemIdx = (py - y + scrollOffset) / itemHeight;
        if (itemIdx >= 0 && itemIdx < (int)items.size()) {
            if (onItemDblClicked) onItemDblClicked(items[itemIdx].id);
        }
    }

    void OnCursorScroll(int px, int py, int delta) override {
        scrollOffset -= delta * itemHeight;
        scrollOffset = (std::max)(0, (std::min)(scrollOffset,
            (int)items.size() * itemHeight - height));
        Repaint();
    }

    void OnPaint() override {
        HDUIPainter::FillRect(x, y, width, height, 0x1A1A1AFF);
        HDUIPainter::WireRect(x, y, width, height, 0x444444FF);

        int visibleItems = height / itemHeight;

        for (int i = 0; i < visibleItems; i++) {
            int itemIdx = i + scrollOffset / itemHeight;
            if (itemIdx >= (int)items.size()) break;

            int itemY = y + i * itemHeight;

            // Selection highlight
            if (itemIdx == selectedIndex) {
                HDUIPainter::FillRect(x, itemY, width, itemHeight, 0x4444AAFF);
            }

            // Item text
            if (font) {
                HDUIPainter::PaintText(font, x + 4, itemY + 3,
                                      items[itemIdx].text.c_str(), 0xFFFFFFFF);
            }
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIListBox - alias for HDUIList
// ═══════════════════════════════════════════════════════════════

class HDUIListBox : public HDUIList {
public:
    HDUIListBox(HDUIWidget* parent, HDFont* font) : HDUIList(parent, font) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIMultiListBox - multi-select list
// ═══════════════════════════════════════════════════════════════

class HDUIMultiListBox : public HDUIList {
public:
    std::vector<bool> selection;

    HDUIMultiListBox(HDUIWidget* parent, HDFont* font) : HDUIList(parent, font) {}

    void OnCursorDown(int button, int px, int py) override {
        if (button != HD_MOUSE_LEFT) return;

        int itemIdx = (py - y + scrollOffset) / itemHeight;
        if (itemIdx >= 0 && itemIdx < (int)items.size()) {
            if (itemIdx >= (int)selection.size()) {
                selection.resize(items.size(), false);
            }
            selection[itemIdx] = !selection[itemIdx];
            items[itemIdx].selected = selection[itemIdx];
            selectedIndex = itemIdx;
            Repaint();
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIProper - property panel
// ═══════════════════════════════════════════════════════════════

class HDUIProper : public HDUIControl {
public:
    struct PropertyRow {
        std::string label;
        HDUIWidget* control = nullptr;
        int type = 0;
    };

    std::vector<PropertyRow> rows;
    HDFont* font = nullptr;
    std::string caption;

    HDUIProper(HDUIWidget* parent, HDFont* font) : font(font) {
        SetSize(250, 400);
    }

    void SetCaption(const std::string& cap) { caption = cap; Repaint(); }

    void AddProperty(const std::string& label, HDUIWidget* control, int type = 0) {
        PropertyRow row;
        row.label = label;
        row.control = control;
        row.type = type;
        rows.push_back(row);
        if (control) AddChild(control);
        Repaint();
    }

    // Overloads for different property types
    void AddProperty(const std::string& label, HDOnBool* value, int type = 0) {
        auto* box = new HDUIBoolBox(this, false, nullptr, font);
        AddProperty(label, box, type);
    }
    void AddProperty(const std::string& label, HDOnFloat* value, int type = 0) {
        auto* box = new HDUIFloatBox(this, 0.0f, nullptr, font);
        AddProperty(label, box, type);
    }
    void AddProperty(const std::string& label, HDOnWString* value, int type = 0) {
        auto* edit = new HDUIEdit(this, font);
        AddProperty(label, edit, type);
    }

    void AddStatic(const std::string& label, int value) {
        auto* stat = new HDUIStatic(this, std::to_string(value), font);
        AddProperty(label, stat, 1);
    }
    void AddStatic(const std::string& label, float value) {
        auto* stat = new HDUIStatic(this, std::to_string(value), font);
        AddProperty(label, stat, 2);
    }
    void AddStatic(const std::string& label, const char* value) {
        auto* stat = new HDUIStatic(this, value, font);
        AddProperty(label, stat, 3);
    }

    void AddHeader(const std::string& text, HDOnVoid* onClick = nullptr, HDOnVoid* onDblClick = nullptr) {
        auto* header = new HDUIHeader(this, text, font);
        AddProperty(text, header, 99);
    }

    void AddSeparator() {
        rows.push_back({"---", nullptr, -1});
    }

    void AddMethod(const std::string& label, HDOnVoid* callback, int type = 0) {
        auto* btn = new HDUIButton(this, label, nullptr);
        AddProperty(label, btn, type);
    }

    void OnPaint() override {
        int rowY = y + 4;

        // Caption
        if (!caption.empty() && font) {
            HDUIPainter::FillRect(x, rowY, width, 20, 0x333333FF);
            HDUIPainter::PaintText(font, x + 4, rowY + 3, caption.c_str(), 0xFFFFFFFF);
            rowY += 24;
        }

        // Property rows
        for (auto& row : rows) {
            if (row.type == -1) {
                // Separator
                HDUIPainter::FillRect(x, rowY, width, 1, 0x444444FF);
                rowY += 8;
                continue;
            }

            if (row.type == 99) {
                // Header
                HDUIPainter::FillRect(x, rowY, width, 20, 0x2A2A2AFF);
                if (font) {
                    HDUIPainter::PaintText(font, x + 4, rowY + 3,
                                          row.label.c_str(), 0xCCCCCCFF);
                }
                rowY += 24;
                continue;
            }

            // Label
            if (font) {
                HDUIPainter::PaintText(font, x + 4, rowY + 3,
                                      row.label.c_str(), 0xAAAAAAFF);
            }

            // Control
            if (row.control) {
                row.control->x = x + 100;
                row.control->y = rowY;
                row.control->width = width - 108;
                row.control->height = 18;
            }

            rowY += 22;
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIProperBind - binds editor objects to property panel
// ═══════════════════════════════════════════════════════════════

class HDUIProperBind {
public:
    HDUIProper* panel = nullptr;

    void Bind(HDUIProper* p) { panel = p; }
    void Unbind() { panel = nullptr; }

    void AddProperty(const std::string& label, HDUIWidget* control, int type = 0) {
        if (panel) panel->AddProperty(label, control, type);
    }
};
