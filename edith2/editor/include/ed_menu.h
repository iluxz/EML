// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Menu System
// Reconstructed from edith.exe RE
//
// Must look identical to original Edith menus.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "ed_ui.h"
#include <string>
#include <vector>
#include <functional>

// Forward declaration
class HDUIMenuSubmenu;

// ═══════════════════════════════════════════════════════════════
// HDUIMenu - popup menu
// ═══════════════════════════════════════════════════════════════

class HDUIMenu : public HDUIControl {
public:
    int x = 0, y = 0;
    int width = 180;
    int itemHeight = 22;
    bool visible = false;
    HDFont* font = nullptr;

    HDUIMenu(HDFont* font) : font(font) {
        SetSize(180, 100);
    }

    virtual ~HDUIMenu() {}

    void ShowFrom(int px, int py) {
        x = px;
        y = py;
        visible = true;
    }

    void Hide(); // Implemented after HDUIMenuSubmenu

    void Clear() {
        for (auto* child : children) delete child;
        children.clear();
    }

    void OnPaint() override {
        if (!visible) return;

        // Menu background
        HDUIPainter::FillRect(x, y, width, height, 0x2A2A2AFF);
        HDUIPainter::WireRect(x, y, width, height, 0x555555FF);

        // Items
        int itemY = y + 2;
        for (auto* child : children) {
            child->x = x + 2;
            child->y = itemY;
            child->width = width - 4;
            child->height = itemHeight;
            child->OnPaint();
            itemY += itemHeight;
        }
    }

    void OnCursorDown(int button, int px, int py) override {
        if (!visible) return;

        // Click outside menu = close
        if (px < x || px > x + width || py < y || py > y + height) {
            Hide();
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuItem - base menu item
// ═══════════════════════════════════════════════════════════════

class HDUIMenuItem : public HDUIControl {
public:
    int itemWidth = 160;
    bool hovered = false;
    bool enabled = true;
    HDFont* font = nullptr;

    HDUIMenuItem(HDFont* font) : font(font) {}

    void SetWidth(int w) { itemWidth = w; }

    void OnCursorEnter() override { hovered = true; }
    void OnCursorLeave() override { hovered = false; }

    virtual void OnActivate() {}
    virtual void OnDeactivate() {}

    void OnPaint() override {
        uint32_t bg = hovered ? 0x444444FF : 0x2A2A2AFF;
        if (!enabled) bg = 0x222222FF;

        HDUIPainter::FillRect(x, y, width, height, bg);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuClick - clickable menu item
// ═══════════════════════════════════════════════════════════════

class HDUIMenuClick : public HDUIMenuItem {
public:
    std::string text;
    HDOnVoid onClick;

    HDUIMenuClick(HDFont* font, const std::string& text, HDOnVoid callback)
        : HDUIMenuItem(font), text(text), onClick(callback) {}

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && enabled && onClick) {
            onClick();
            // Close parent menu
            auto* menu = dynamic_cast<HDUIMenu*>(parent);
            if (menu) menu->Hide();
        }
    }

    void OnPaint() override {
        HDUIMenuItem::OnPaint();
        if (font) {
            uint32_t color = enabled ? 0xFFFFFFFF : 0x666666FF;
            HDUIPainter::PaintText(font, x + 8, y + 4, text.c_str(), color);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuCommand - menu command (alias for HDUIMenuClick)
// ═══════════════════════════════════════════════════════════════

class HDUIMenuCommand : public HDUIMenuClick {
public:
    int shortcut = 0;

    HDUIMenuCommand(HDFont* font, const std::string& text,
                    HDOnVoid callback, int shortcut = 0)
        : HDUIMenuClick(font, text, callback), shortcut(shortcut) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuToggle - toggle menu item
// ═══════════════════════════════════════════════════════════════

class HDUIMenuToggle : public HDUIMenuItem {
public:
    std::string text;
    bool* value = nullptr;
    HDOnVoid onChange;

    HDUIMenuToggle(HDFont* font, const std::string& text,
                   bool* val, HDOnVoid callback)
        : HDUIMenuItem(font), text(text), value(val), onChange(callback) {}

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT && enabled && value) {
            *value = !*value;
            if (onChange) onChange();
            Repaint();
        }
    }

    void OnPaint() override {
        HDUIMenuItem::OnPaint();

        // Checkbox
        HDUIPainter::FillRect(x + 4, y + 4, 14, 14, 0x222222FF);
        HDUIPainter::WireRect(x + 4, y + 4, 14, 14, 0x888888FF);
        if (value && *value) {
            HDUIPainter::FillRect(x + 7, y + 7, 8, 8, 0x44FF44FF);
        }

        // Text
        if (font) {
            HDUIPainter::PaintText(font, x + 24, y + 4, text.c_str(), 0xFFFFFFFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuSeparator - visual separator line
// ═══════════════════════════════════════════════════════════════

class HDUIMenuSeparator : public HDUIMenuItem {
public:
    HDUIMenuSeparator(HDFont* font) : HDUIMenuItem(font) {}

    void OnPaint() override {
        HDUIPainter::FillRect(x + 4, y + height / 2, width - 8, 1, 0x555555FF);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuSubmenu - submenu (opens on hover)
// ═══════════════════════════════════════════════════════════════

class HDUIMenuSubmenu : public HDUIMenuItem {
public:
    std::string text;
    HDUIMenu* subMenu = nullptr;
    bool expanded = false;
    HDFont* subFont = nullptr;

    HDUIMenuSubmenu(HDFont* font, const std::string& text, HDFont* subFont = nullptr)
        : HDUIMenuItem(font), text(text), subFont(subFont ? subFont : font)
    {
        subMenu = new HDUIMenu(subFont);
    }

    ~HDUIMenuSubmenu() {
        delete subMenu;
    }

    void Hide() {
        expanded = false;
        if (subMenu) subMenu->visible = false;
    }

    void OnDeactivate() override {
        expanded = false;
        if (subMenu) subMenu->Hide();
    }

    void OnActivate() override {
        expanded = true;
        if (subMenu) subMenu->ShowFrom(x + width, y);
    }

    void OnPaint() override {
        HDUIMenuItem::OnPaint();

        if (font) {
            HDUIPainter::PaintText(font, x + 8, y + 4, text.c_str(), 0xFFFFFFFF);
            // Submenu arrow
            HDUIPainter::PaintText(font, x + width - 14, y + 4, ">", 0x888888FF);
        }

        // Paint submenu
        if (expanded && subMenu) {
            subMenu->OnPaint();
        }
    }

    void OnCursorDown(int button, int px, int py) override {
        if (button == HD_MOUSE_LEFT) {
            expanded = !expanded;
            if (expanded && subMenu) {
                subMenu->ShowFrom(x + width, y);
            } else if (subMenu) {
                subMenu->Hide();
            }
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenuPanel - menu panel with buttons
// ═══════════════════════════════════════════════════════════════

class HDUIMenuPanel : public HDUIControl {
public:
    HDFont* font = nullptr;

    HDUIMenuPanel(HDFont* font) : font(font) {}

    void AddButton(const std::string& text, HDUIMenu* menu) {
        auto* btn = new HDUITextButton(this, text, font, [menu]() {
            if (menu) {
                menu->ShowFrom(0, 30);
            }
        });
        AddChild(btn);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMenu::Hide implementation (after HDUIMenuSubmenu is defined)
// ═══════════════════════════════════════════════════════════════

inline void HDUIMenu::Hide() {
    visible = false;
    for (auto* child : children) {
        auto* sub = dynamic_cast<HDUIMenuSubmenu*>(child);
        if (sub) sub->Hide();
    }
}

// ═══════════════════════════════════════════════════════════════
// Global menu functions (match original hdUIMenu*)
// ═══════════════════════════════════════════════════════════════

inline void hdUIMenuClose() {
    // Close all open menus
}
