// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Dialog System
// Reconstructed from edith.exe RE
//
// Must look identical to original Edith dialogs.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "ed_ui.h"
#include <string>
#include <vector>
#include <functional>
#include <filesystem>

// ═══════════════════════════════════════════════════════════════
// HDUIBaseDialog - base dialog window
// ═══════════════════════════════════════════════════════════════

class HDUIBaseDialog : public HDUIControl {
public:
    std::string title;
    bool modal = false;
    bool visible = false;
    HDFont* font = nullptr;
    HDFont* titleFont = nullptr;

    HDOnVoid onClose;

    HDUIBaseDialog(const std::string& title, HDFont* font, HDFont* titleFont = nullptr)
        : title(title), font(font), titleFont(titleFont ? titleFont : font) {
        SetSize(400, 300);
        visible = false;
    }

    virtual ~HDUIBaseDialog() {}

    void Center() {
        // Center on screen (would use actual screen size in real impl)
        x = (1920 - width) / 2;
        y = (1080 - height) / 2;
    }

    void Show() {
        visible = true;
        Center();
    }

    void Hide() {
        visible = false;
        if (onClose) onClose();
    }

    void OnPaint() override {
        if (!visible) return;

        // Dim background
        HDUIPainter::FillRect(0, 0, 1920, 1080, 0x00000080);

        // Dialog background
        HDUIPainter::FillRect(x, y, width, height, 0x2A2A2AFF);
        HDUIPainter::WireRect(x, y, width, height, 0x555555FF);

        // Title bar
        HDUIPainter::FillRect(x, y, width, 24, 0x3A3A3AFF);
        if (titleFont) {
            HDUIPainter::PaintText(titleFont, x + 8, y + 4, title.c_str(), 0xFFFFFFFF);
        }

        // Close button
        HDUIPainter::FillRect(x + width - 24, y + 4, 18, 18, 0xCC4444FF);
        if (font) {
            HDUIPainter::PaintText(font, x + width - 20, y + 6, "X", 0xFFFFFFFF);
        }
    }

    void OnCursorDown(int button, int px, int py) override {
        if (!visible) return;

        // Close button
        if (px >= x + width - 24 && px < x + width - 6 &&
            py >= y + 4 && py < y + 22) {
            Hide();
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIMessageBox - simple message box
// ═══════════════════════════════════════════════════════════════

class HDUIMessageBox : public HDUIBaseDialog {
public:
    std::string message;
    HDUIBaseButton* okButton = nullptr;

    HDUIMessageBox(const std::string& title, HDOnVoid onOk = nullptr,
                   HDFont* font = nullptr, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont)
    {
        okButton = new HDUIButton(this, "OK", [this]() { Hide(); });
        AddChild(okButton);
    }

    void SetMessage(const std::string& msg) {
        message = msg;
    }

    void OnPaint() override {
        HDUIBaseDialog::OnPaint();
        if (!visible) return;

        // Message text
        if (font) {
            HDUIPainter::PaintText(font, x + 20, y + 40, message.c_str(), 0xFFFFFFFF);
        }

        // OK button
        if (okButton) {
            okButton->x = x + width / 2 - 40;
            okButton->y = y + height - 40;
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIConfirmBox - Yes/No/Cancel dialog
// ═══════════════════════════════════════════════════════════════

class HDUIConfirmBox : public HDUIBaseDialog {
public:
    std::string message;
    HDOnVoid onYes;
    HDOnVoid onNo;
    HDOnVoid onCancel;

    HDUIConfirmBox(const std::string& title, HDOnVoid yes = nullptr,
                   HDOnVoid no = nullptr, HDOnVoid cancel = nullptr,
                   HDFont* font = nullptr, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont),
          onYes(yes), onNo(no), onCancel(cancel)
    {
        SetSize(400, 180);

        auto* yesBtn = new HDUIButton(this, "Yes", [this]() {
            Hide();
            if (onYes) onYes();
        });
        yesBtn->x = x + 60;
        yesBtn->y = y + height - 50;
        AddChild(yesBtn);

        auto* noBtn = new HDUIButton(this, "No", [this]() {
            Hide();
            if (onNo) onNo();
        });
        noBtn->x = x + 160;
        noBtn->y = y + height - 50;
        AddChild(noBtn);

        auto* cancelBtn = new HDUIButton(this, "Cancel", [this]() {
            Hide();
            if (onCancel) onCancel();
        });
        cancelBtn->x = x + 260;
        cancelBtn->y = y + height - 50;
        AddChild(cancelBtn);
    }

    void SetMessage(const std::string& msg) {
        message = msg;
    }

    void OnPaint() override {
        HDUIBaseDialog::OnPaint();
        if (!visible) return;

        if (font) {
            HDUIPainter::PaintText(font, x + 20, y + 40, message.c_str(), 0xFFFFFFFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIInputBox - text input dialog
// ═══════════════════════════════════════════════════════════════

class HDUIInputBox : public HDUIBaseDialog {
public:
    HDOnWString onResult;
    HDUIEdit* input = nullptr;

    HDUIInputBox(const std::string& title, HDOnWString result = nullptr,
                 HDOnVoid cancel = nullptr, HDFont* font = nullptr,
                 HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont), onResult(result)
    {
        SetSize(400, 160);

        input = new HDUIEdit(this, font);
        input->x = x + 20;
        input->y = y + 50;
        input->width = width - 40;
        AddChild(input);

        auto* okBtn = new HDUIButton(this, "OK", [this]() {
            if (onResult && input) {
                onResult(std::wstring(input->text.begin(), input->text.end()));
            }
            Hide();
        });
        okBtn->x = x + width / 2 - 40;
        okBtn->y = y + height - 45;
        AddChild(okBtn);

        auto* cancelBtn = new HDUIButton(this, "Cancel", [this]() {
            Hide();
        });
        cancelBtn->x = x + width / 2 + 20;
        cancelBtn->y = y + height - 45;
        AddChild(cancelBtn);
    }

    void OnPaint() override {
        HDUIBaseDialog::OnPaint();
        if (!visible) return;

        if (font) {
            HDUIPainter::PaintText(font, x + 20, y + 32, title.c_str(), 0xCCCCCCFF);
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIDialogSize - resizable dialog
// ═══════════════════════════════════════════════════════════════

class HDUIDialogSize : public HDUIBaseDialog {
public:
    int minWidth = 200;
    int minHeight = 150;
    int maxWidth = 1920;
    int maxHeight = 1080;

    // Persisted size
    int savedWidth = 400;
    int savedHeight = 300;
    std::string configName;

    HDUIDialogSize(const std::string& title, const std::string& configName,
                   HDFont* font = nullptr, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont), configName(configName)
    {
        SetSize(savedWidth, savedHeight);
    }

    void OnUISave(HDData* data) {
        if (!data) return;
        data->WriteInt("width", width);
        data->WriteInt("height", height);
    }

    void OnUILoad(HDData* data) {
        if (!data) return;
        width = data->ReadInt("width", savedWidth);
        height = data->ReadInt("height", savedHeight);
    }

    void OnSize(int w, int h) override {
        width = (std::max)(minWidth, (std::min)(maxWidth, w));
        height = (std::max)(minHeight, (std::min)(maxHeight, h));
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUISizeDialog - fixed-size dialog with layout helpers
// ═══════════════════════════════════════════════════════════════

class HDUISizeDialog : public HDUIBaseDialog {
public:
    HDUISizeDialog(const std::string& title, HDFont* font, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont) {}

    HDUIWidget* CreateStretched(int type) {
        auto* widget = new HDUIControl();
        widget->width = width - 20;
        widget->height = type;
        AddChild(widget);
        return widget;
    }

    HDUIWidget* CreateFixed(int height) {
        auto* widget = new HDUIControl();
        widget->width = width - 20;
        widget->height = height;
        AddChild(widget);
        return widget;
    }

    void AddSeparator() {
        // Visual separator line
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIHSizeDialog - horizontal size dialog
// ═══════════════════════════════════════════════════════════════

class HDUIHSizeDialog : public HDUIBaseDialog {
public:
    HDUIHSizeDialog(const std::string& title, HDFont* font, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont) {}

    void AddDivider() {}
    void AddSeparator() {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIVSizeDialog - vertical size dialog
// ═══════════════════════════════════════════════════════════════

class HDUIVSizeDialog : public HDUIBaseDialog {
public:
    HDUIVSizeDialog(HDUIDialogSize* parent, const std::string& title,
                    HDFont* font, int flags = 0)
        : HDUIBaseDialog(title, font) {}
};

// ═══════════════════════════════════════════════════════════════
// HDUIGrowDialog - auto-growing dialog
// ═══════════════════════════════════════════════════════════════

class HDUIGrowDialog : public HDUIBaseDialog {
public:
    HDUIGrowDialog(const std::string& title, HDFont* font, HDFont* titleFont = nullptr)
        : HDUIBaseDialog(title, font, titleFont) {}

    void Remargin() {
        // Recalculate child positions
    }

    void Stretch() {
        // Stretch to fit content
    }

    void OnResize() override {
        Remargin();
    }

    void OnSize(int w, int h) override {
        width = w;
        height = h;
        Stretch();
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIDialogRecent - recent files dialog
// ═══════════════════════════════════════════════════════════════

class HDUIDialogRecent : public HDUIBaseDialog {
public:
    std::vector<std::string> recentFiles;
    HDUIList* list = nullptr;
    int maxRecords = 20;

    HDUIDialogRecent(const std::string& title, int maxRecords = 20,
                     HDFont* font = nullptr)
        : HDUIBaseDialog(title, font), maxRecords(maxRecords)
    {
        list = new HDUIList(this, font);
        AddChild(list);
    }

    void AddRecord(const std::string& path) {
        // Remove if already exists
        auto it = std::find(recentFiles.begin(), recentFiles.end(), path);
        if (it != recentFiles.end()) {
            recentFiles.erase(it);
        }

        // Add to front
        recentFiles.insert(recentFiles.begin(), path);

        // Trim
        if ((int)recentFiles.size() > maxRecords) {
            recentFiles.resize(maxRecords);
        }

        RefreshList();
    }

    void RemoveRecord(const std::string& path) {
        auto it = std::find(recentFiles.begin(), recentFiles.end(), path);
        if (it != recentFiles.end()) {
            recentFiles.erase(it);
            RefreshList();
        }
    }

    void Clear() {
        recentFiles.clear();
        RefreshList();
    }

    void RefreshList() {
        if (!list) return;
        list->Clear();
        for (const auto& file : recentFiles) {
            // Show just filename
            std::filesystem::path p(file);
            list->AddItem(p.filename().string());
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUIOpenFileBrowser - open file dialog
// ═══════════════════════════════════════════════════════════════

class HDUIOpenFileBrowser : public HDUIBaseDialog {
public:
    HDOnWString onFilePicked;
    HDOnWString onPath;
    HDOnVoid onHome;
    HDOnVoid onCreateFolder;
    HDOnWString onFileRename;
    HDOnWString onFileDelete;
    HDOnWString onFolderRename;
    HDOnWString onFolderDelete;

    std::wstring currentPath;
    std::string filter;
    HDUIList* fileList = nullptr;
    HDUIEdit* pathEdit = nullptr;

    HDUIOpenFileBrowser(const std::string& title, const std::wstring& startPath,
                        const std::string& filter = "*.*",
                        HDFont* font = nullptr)
        : HDUIBaseDialog(title, font), filter(filter)
    {
        SetSize(600, 400);
        currentPath = startPath;

        fileList = new HDUIList(this, font);
        fileList->x = x + 10;
        fileList->y = y + 60;
        fileList->width = width - 20;
        fileList->height = height - 110;
        AddChild(fileList);

        pathEdit = new HDUIEdit(this, font);
        pathEdit->x = x + 10;
        pathEdit->y = y + 30;
        pathEdit->width = width - 20;
        AddChild(pathEdit);

        RefreshFiles();
    }

    void RefreshFiles() {
        if (!fileList) return;
        fileList->Clear();

        namespace fs = std::filesystem;
        try {
            for (const auto& entry : fs::directory_iterator(currentPath)) {
                if (entry.is_directory()) {
                    fileList->AddItem("[DIR] " + entry.path().filename().string());
                } else {
                    fileList->AddItem(entry.path().filename().string());
                }
            }
        } catch (...) {}
    }

    bool OnFilePicked(const std::wstring& path) {
        if (onFilePicked) onFilePicked(path);
        return true;
    }

    bool OnPath(const std::wstring& path) {
        currentPath = path;
        RefreshFiles();
        if (onPath) onPath(path);
        return true;
    }

    bool OnHome() {
        if (onHome) onHome();
        return true;
    }

    bool OnCreateFolder() {
        if (onCreateFolder) onCreateFolder();
        return true;
    }

    bool OnFileRename(const std::wstring& oldPath, const std::wstring& newPath) {
        if (onFileRename) onFileRename(newPath);
        return true;
    }

    bool OnFileDelete(const std::wstring& path) {
        if (onFileDelete) onFileDelete(path);
        return true;
    }

    bool OnFolderRename(const std::wstring& oldPath, const std::wstring& newPath) {
        if (onFolderRename) onFolderRename(newPath);
        return true;
    }

    bool OnFolderDelete(const std::wstring& path) {
        if (onFolderDelete) onFolderDelete(path);
        return true;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDUISaveFileBrowser - save file dialog
// ═══════════════════════════════════════════════════════════════

class HDUISaveFileBrowser : public HDUIOpenFileBrowser {
public:
    HDUISaveFileBrowser(const std::string& title, const std::wstring& startPath,
                        const std::string& filter = "*.*",
                        HDFont* font = nullptr)
        : HDUIOpenFileBrowser(title, startPath, filter, font) {}
};

// ═══════════════════════════════════════════════════════════════
// Global dialog helpers (match original hdUI* functions)
// ═══════════════════════════════════════════════════════════════

// Show open file dialog
inline void hdUIOpenFile(const std::wstring& title, const std::wstring& filter,
                         HDUIDialogRecent* recent, HDOnWString callback,
                         int flags = 0)
{
    // In real impl, shows native file dialog
    // For now, would use HDUIOpenFileBrowser
}

// Show save file dialog
inline void hdUISaveFile(const std::wstring& title, const std::wstring& filter,
                         HDUIDialogRecent* recent, HDOnWString callback)
{
    // Similar to open, but with overwrite confirmation
}

// Confirm overwrite (the function that exists but doesn't protect against CREATE_ALWAYS)
inline void hdUIConfirmOverwrite(const std::wstring& path, HDOnVoid onConfirm) {
    // In Edith 2, this should also create a backup!
    if (onConfirm) onConfirm();
}
