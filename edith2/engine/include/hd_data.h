// ═══════════════════════════════════════════════════════════════
// Haydee Engine - HDData Serialization
// Reconstructed from haydee.dll RE
// Handles HD_DATA_TXT format (.edith, .coms, .mtl files)
//
// Format: UTF-16LE text with BOM
// Structure: { name value; name value; ... nested { ... } }
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include <vector>
#include <memory>
#include <fstream>
#include <sstream>
#include <cstdarg>

// ═══════════════════════════════════════════════════════════════
// HDData - tree-based data node (like XML/JSON)
// ═══════════════════════════════════════════════════════════════

class HDData {
public:
    HDData() {}
    ~HDData() {}

    // Create a named child node
    HDData* Create(const char* name) {
        auto node = std::make_unique<HDData>();
        node->name = name;
        node->parent = this;
        children.push_back(std::move(node));
        return children.back().get();
    }

    // Find child by name
    HDData* Locate(const char* name) const {
        for (const auto& child : children) {
            if (child->name == name) return child.get();
        }
        return nullptr;
    }

    // Get head/next for iteration
    HDData* GetHead() const {
        return children.empty() ? nullptr : children[0].get();
    }

    HDData* GetNext() const {
        if (!parent) return nullptr;
        for (size_t i = 0; i < parent->children.size(); i++) {
            if (parent->children[i].get() == this) {
                if (i + 1 < parent->children.size())
                    return parent->children[i + 1].get();
                return nullptr;
            }
        }
        return nullptr;
    }

    const char* GetName() const { return name.c_str(); }
    void SetName(const char* n) { name = n; }

    // ── Read Int ──
    int ReadInt(const char* name, int defaultVal = 0) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        if (node->intValue.has_value()) return *node->intValue;
        return defaultVal;
    }

    // ── Write Int ──
    void WriteInt(const char* name, int value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->intValue = value;
        node->strValue.clear();
    }

    // ── Read Float ──
    float ReadFloat(const char* name, float defaultVal = 0.0f) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        if (node->floatValue.has_value()) return *node->floatValue;
        if (node->intValue.has_value()) return (float)*node->intValue;
        return defaultVal;
    }

    // ── Write Float ──
    void WriteFloat(const char* name, float value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->floatValue = value;
        node->strValue.clear();
    }

    // ── Read Float2 ──
    HDFloat2 ReadFloat2(const char* name, const HDFloat2& defaultVal = {}) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        return node->float2Value.value_or(defaultVal);
    }

    // ── Write Float2 ──
    void WriteFloat2(const char* name, const HDFloat2& value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->float2Value = value;
        node->strValue.clear();
    }

    // ── Read Float3 ──
    HDFloat3 ReadFloat3(const char* name, const HDFloat3& defaultVal = {}) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        return node->float3Value.value_or(defaultVal);
    }

    // ── Write Float3 ──
    void WriteFloat3(const char* name, const HDFloat3& value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->float3Value = value;
        node->strValue.clear();
    }

    // ── Read Bool ──
    bool ReadBool(const char* name, bool defaultVal = false) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        if (node->boolValue.has_value()) return *node->boolValue;
        return defaultVal;
    }

    // ── Write Bool ──
    void WriteBool(const char* name, bool value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->boolValue = value;
        node->strValue.clear();
    }

    // ── Read String (wide) ──
    HDWString ReadString(const char* name, const wchar_t* defaultVal = L"") const {
        auto* node = Locate(name);
        if (!node) return HDWString(defaultVal);
        if (!node->strValue.empty()) return HDWString(node->strValue.c_str());
        return HDWString(defaultVal);
    }

    // ── Write String (wide) ──
    void WriteString(const char* name, const wchar_t* value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->strValue = HDWString(value).ToStdString();
        node->intValue.reset();
        node->floatValue.reset();
    }

    // ── Read Name (narrow) ──
    const char* ReadName(const char* name, const char* defaultVal = "") const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        if (!node->strValue.empty()) return node->strValue.c_str();
        return defaultVal;
    }

    // ── Write Name (narrow) ──
    void WriteName(const char* name, const char* value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->strValue = value;
        node->intValue.reset();
        node->floatValue.reset();
    }

    // ── Read Color ──
    HDColor ReadColor(const char* name, const HDColor& defaultVal = HDColor()) const {
        auto* node = Locate(name);
        if (!node) return defaultVal;
        if (node->colorValue.has_value()) return *node->colorValue;
        return defaultVal;
    }

    // ── Write Color ──
    void WriteColor(const char* name, const HDColor& value) {
        auto* node = Locate(name);
        if (!node) node = Create(name);
        node->colorValue = value;
        node->strValue.clear();
    }

    // ═══════════════════════════════════════════════════════════
    // Text Parser (HD_DATA_TXT format)
    // ═══════════════════════════════════════════════════════════

    // Parse from UTF-8 string (already converted from UTF-16)
    bool ParseFromText(const std::string& text) {
        size_t pos = 0;
        return ParseNode(text, pos, this);
    }

    // Serialize to text
    std::string ToText() const {
        std::ostringstream oss;
        WriteNodeText(oss, this, 0);
        return oss.str();
    }

    // Save to file (UTF-16LE with BOM)
    bool SaveToFile(const wchar_t* path) const {
        std::string utf8 = ToText();
        
        // Convert UTF-8 to UTF-16LE
        std::wstring wstr;
        for (size_t i = 0; i < utf8.size(); ) {
            uint32_t ch = 0;
            int bytes = 0;
            unsigned char c = utf8[i];
            if (c < 0x80) { ch = c; bytes = 1; }
            else if ((c & 0xE0) == 0xC0) { ch = c & 0x1F; bytes = 2; }
            else if ((c & 0xF0) == 0xE0) { ch = c & 0x0F; bytes = 3; }
            else { i++; continue; }
            for (int j = 1; j < bytes && i + j < utf8.size(); j++)
                ch = (ch << 6) | (utf8[i + j] & 0x3F);
            wstr += (wchar_t)ch;
            i += bytes;
        }

        std::ofstream file(path, std::ios::binary);
        if (!file) return false;

        // Write BOM
        file.put((char)0xFF);
        file.put((char)0xFE);

        // Write UTF-16LE content
        file.write((const char*)wstr.c_str(), wstr.size() * sizeof(wchar_t));
        return file.good();
    }

    // Load from file (auto-detect encoding)
    bool LoadFromFile(const wchar_t* path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;

        std::vector<char> buf((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
        if (buf.size() < 2) return false;

        std::string utf8;

        // Detect encoding
        if ((unsigned char)buf[0] == 0xFF && (unsigned char)buf[1] == 0xFE) {
            // UTF-16LE with BOM
            utf8 = Utf16ToUtf8((const uint8_t*)buf.data() + 2, buf.size() - 2, false);
        } else if ((unsigned char)buf[0] == 0xFE && (unsigned char)buf[1] == 0xFF) {
            // UTF-16BE with BOM
            utf8 = Utf16ToUtf8((const uint8_t*)buf.data() + 2, buf.size() - 2, true);
        } else {
            // Assume UTF-8/ASCII
            utf8 = std::string(buf.begin(), buf.end());
        }

        return ParseFromText(utf8);
    }

private:
    std::string name;
    std::vector<std::unique_ptr<HDData>> children;
    HDData* parent = nullptr;

    // Value storage (only one is active at a time)
    std::optional<int> intValue;
    std::optional<float> floatValue;
    std::optional<HDFloat2> float2Value;
    std::optional<HDFloat3> float3Value;
    std::optional<bool> boolValue;
    std::optional<HDColor> colorValue;
    std::string strValue;

    // ── Text Parser ──
    static void SkipWhitespace(const std::string& text, size_t& pos) {
        while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' ||
               text[pos] == '\r' || text[pos] == '\n')) {
            pos++;
        }
    }

    static bool ParseNode(const std::string& text, size_t& pos, HDData* node) {
        SkipWhitespace(text, pos);

        while (pos < text.size()) {
            SkipWhitespace(text, pos);
            if (pos >= text.size()) break;

            // Check for closing brace
            if (text[pos] == '}') {
                pos++;
                return true;
            }

            // Read property name
            std::string propName;
            while (pos < text.size() && text[pos] != ' ' && text[pos] != '\t' &&
                   text[pos] != '\r' && text[pos] != '\n' && text[pos] != '{') {
                propName += text[pos++];
            }

            if (propName.empty()) {
                pos++;
                continue;
            }

            SkipWhitespace(text, pos);

            // Check if this is a nested block
            if (pos < text.size() && text[pos] == '{') {
                pos++; // skip '{'
                HDData* child = node->Create(propName.c_str());
                ParseNode(text, pos, child);
                continue;
            }

            // Read value until semicolon
            std::string value;
            while (pos < text.size() && text[pos] != ';' && text[pos] != '}') {
                value += text[pos++];
            }
            if (pos < text.size() && text[pos] == ';') pos++;

            // Trim value
            while (!value.empty() && (value.back() == ' ' || value.back() == '\t' ||
                   value.back() == '\r' || value.back() == '\n')) {
                value.pop_back();
            }
            while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
                value.erase(value.begin());
            }

            // Store value
            HDData* child = node->Create(propName.c_str());
            child->SetRawValue(value);
        }

        return true;
    }

    void SetRawValue(const std::string& val) {
        strValue = val;

        // Try to detect type
        if (val == "true") { boolValue = true; return; }
        if (val == "false") { boolValue = false; return; }

        // Try int
        try {
            size_t end;
            int ival = std::stoi(val, &end);
            if (end == val.size()) { intValue = ival; return; }
        } catch (...) {}

        // Try float
        try {
            size_t end;
            float fval = std::stof(val, &end);
            if (end == val.size()) { floatValue = fval; return; }
        } catch (...) {}
    }

    static void WriteNodeText(std::ostringstream& oss, const HDData* node, int indent) {
        std::string tabs(indent, '\t');

        for (const auto& child : node->children) {
            if (!child->children.empty()) {
                // Nested block
                oss << tabs << child->name << "\n";
                oss << tabs << "{\n";
                WriteNodeText(oss, child.get(), indent + 1);
                oss << tabs << "}\n";
            } else {
                // Property
                oss << tabs << child->name << " ";

                if (child->boolValue.has_value()) {
                    oss << (*child->boolValue ? "true" : "false");
                } else if (child->intValue.has_value()) {
                    oss << *child->intValue;
                } else if (child->floatValue.has_value()) {
                    // Format float like Edith does
                    float f = *child->floatValue;
                    if (f == (int)f && fabsf(f) < 1e6)
                        oss << (int)f << ".0";
                    else
                        oss << f;
                } else if (child->float2Value.has_value()) {
                    auto& v = *child->float2Value;
                    oss << v.x << " " << v.y;
                } else if (child->float3Value.has_value()) {
                    auto& v = *child->float3Value;
                    oss << v.x << " " << v.y << " " << v.z;
                } else if (child->colorValue.has_value()) {
                    auto& c = *child->colorValue;
                    oss << (int)c.r << " " << (int)c.g << " " << (int)c.b << " " << (int)c.a;
                } else {
                    oss << child->strValue;
                }

                oss << ";\n";
            }
        }
    }

    static std::string Utf16ToUtf8(const uint8_t* data, size_t size, bool bigEndian) {
        std::string result;
        for (size_t i = 0; i + 1 < size; i += 2) {
            uint16_t ch;
            if (bigEndian) ch = (data[i] << 8) | data[i + 1];
            else ch = data[i] | (data[i + 1] << 8);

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
};

// Global data instance (like original)
inline HDData* hdDataLoad(const wchar_t* path) {
    auto* data = new HDData();
    if (!data->LoadFromFile(path)) {
        delete data;
        return nullptr;
    }
    return data;
}

inline bool hdDataSave(HDData* data, const wchar_t* path) {
    if (!data) return false;
    return data->SaveToFile(path);
}
