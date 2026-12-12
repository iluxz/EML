// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Material System
// Reconstructed from haydee.dll RE
// Handles HD_DATA_TXT .mtl format
//
// Format:
// HD_DATA_TXT 300
// material
// {
//     type OPAQUE;
//     twoSided false;
//     width 64.0;
//     height 64.0;
//     diffuseMap "path\to\texture.dds";
//     emissionMap "path\to\emission.dds";
//     speculars 0.2 0.5 0.0;
//     surface Default;
// }
//
// NOTE: .mtl files are plain ASCII, NOT UTF-16 (unlike .edith)
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include "hd_fileio.h"
#include <string>
#include <fstream>
#include <sstream>

// ═══════════════════════════════════════════════════════════════
// Material types
// NOTE: Windows wingdi.h defines OPAQUE and TRANSPARENT as macros,
// so we use prefixed enum values to avoid conflicts.
// ═══════════════════════════════════════════════════════════════

enum class MaterialType {
    MatOpaque,
    MatTransparent,
    MatAdditive,
};

enum class SurfaceType {
    Default,
    Metal,
    Wood,
    Stone,
    Glass,
    Water,
    Flesh,
};

// ═══════════════════════════════════════════════════════════════
// HDMaterial - material definition
// ═══════════════════════════════════════════════════════════════

struct HDMaterial {
    MaterialType type = MaterialType::MatOpaque;
    bool twoSided = false;
    float width = 64.0f;
    float height = 64.0f;

    std::string diffuseMap;      // e.g., "Props\Pipes\Pipe.mtl" -> "Props\Pipes\Pipe_D.dds"
    std::string emissionMap;     // e.g., "Props\Light\light_E.dds"
    std::string normalMap;       // e.g., "Items\Common\AmmoBox_N.dds"
    std::string specularMap;

    float speculars[3] = {0.2f, 0.5f, 0.0f}; // R, G, B specular intensity

    SurfaceType surface = SurfaceType::Default;

    // Load from .mtl file (ASCII format)
    bool LoadFromFile(const wchar_t* path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;

        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        file.close();

        return ParseFromText(content);
    }

    // Parse from text
    bool ParseFromText(const std::string& text) {
        size_t pos = 0;

        // Skip header
        pos = text.find("material");
        if (pos == std::string::npos) return false;
        pos = text.find('{', pos);
        if (pos == std::string::npos) return false;
        pos++; // skip '{'

        // Parse properties
        while (pos < text.size()) {
            // Skip whitespace
            while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' ||
                   text[pos] == '\r' || text[pos] == '\n')) pos++;
            if (pos >= text.size() || text[pos] == '}') break;

            // Read property name
            std::string propName;
            while (pos < text.size() && text[pos] != ' ' && text[pos] != '\t' &&
                   text[pos] != '\r' && text[pos] != '\n') {
                propName += text[pos++];
            }

            // Skip whitespace
            while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t')) pos++;

            // Read value until semicolon
            std::string value;
            while (pos < text.size() && text[pos] != ';' && text[pos] != '}') {
                value += text[pos++];
            }
            if (pos < text.size() && text[pos] == ';') pos++;

            // Trim
            while (!value.empty() && (value.back() == ' ' || value.back() == '\t' ||
                   value.back() == '\r' || value.back() == '\n')) value.pop_back();

            // Remove quotes from string values
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }

            // Apply property
            ApplyProperty(propName, value);
        }

        return true;
    }

    // Save to .mtl file (ASCII format, NOT UTF-16)
    bool SaveToFile(const wchar_t* path) const {
        std::ofstream file(path, std::ios::binary);
        if (!file) return false;

        file << "HD_DATA_TXT 300\n";
        file << "material\n";
        file << "{\n";
        file << "\ttype " << (type == MaterialType::MatOpaque ? "OPAQUE" :
                               type == MaterialType::MatTransparent ? "TRANSPARENT" : "ADDITIVE") << ";\n";
        file << "\ttwoSided " << (twoSided ? "true" : "false") << ";\n";
        file << "\twidth " << width << ";\n";
        file << "\theight " << height << ";\n";

        if (!diffuseMap.empty())
            file << "\tdiffuseMap \"" << diffuseMap << "\";\n";
        if (!emissionMap.empty())
            file << "\temissionMap \"" << emissionMap << "\";\n";
        if (!normalMap.empty())
            file << "\tnormalMap \"" << normalMap << "\";\n";

        file << "\tspeculars " << speculars[0] << " " << speculars[1] << " " << speculars[2] << ";\n";
        file << "\tsurface " << SurfaceToString(surface) << ";\n";
        file << "}\n";

        return file.good();
    }

private:
    void ApplyProperty(const std::string& name, const std::string& value) {
        if (name == "type") {
            if (value == "OPAQUE") type = MaterialType::MatOpaque;
            else if (value == "TRANSPARENT") type = MaterialType::MatTransparent;
            else if (value == "ADDITIVE") type = MaterialType::MatAdditive;
        }
        else if (name == "twoSided") {
            twoSided = (value == "true");
        }
        else if (name == "width") {
            width = (float)atof(value.c_str());
        }
        else if (name == "height") {
            height = (float)atof(value.c_str());
        }
        else if (name == "diffuseMap") {
            diffuseMap = value;
        }
        else if (name == "emissionMap") {
            emissionMap = value;
        }
        else if (name == "normalMap") {
            normalMap = value;
        }
        else if (name == "specularMap") {
            specularMap = value;
        }
        else if (name == "speculars") {
            sscanf_s(value.c_str(), "%f %f %f", &speculars[0], &speculars[1], &speculars[2]);
        }
        else if (name == "surface") {
            surface = StringToSurface(value);
        }
    }

    static SurfaceType StringToSurface(const std::string& s) {
        if (s == "Metal") return SurfaceType::Metal;
        if (s == "Wood") return SurfaceType::Wood;
        if (s == "Stone") return SurfaceType::Stone;
        if (s == "Glass") return SurfaceType::Glass;
        if (s == "Water") return SurfaceType::Water;
        if (s == "Flesh") return SurfaceType::Flesh;
        return SurfaceType::Default;
    }

    static std::string SurfaceToString(SurfaceType s) {
        switch (s) {
            case SurfaceType::Metal: return "Metal";
            case SurfaceType::Wood: return "Wood";
            case SurfaceType::Stone: return "Stone";
            case SurfaceType::Glass: return "Glass";
            case SurfaceType::Water: return "Water";
            case SurfaceType::Flesh: return "Flesh";
            default: return "Default";
        }
    }
};

// ═══════════════════════════════════════════════════════════════
// HDEMaterial - editor material wrapper
// ═══════════════════════════════════════════════════════════════

class HDEMaterial {
    HDMaterial material;
    std::wstring filePath;
public:
    HDEMaterial() {}
    ~HDEMaterial() {}

    bool Load(const wchar_t* path) {
        filePath = path;
        return material.LoadFromFile(path);
    }

    bool Save() const {
        if (filePath.empty()) return false;
        return material.SaveToFile(filePath.c_str());
    }

    bool SaveAs(const wchar_t* path) {
        filePath = path;
        return material.SaveToFile(path);
    }

    const HDMaterial& Get() const { return material; }
    HDMaterial& Get() { return material; }

    operator bool() const { return !filePath.empty(); }
    operator const HDMaterial*() const { return &material; }
    operator HDMaterial*() { return &material; }
    operator const wchar_t*() const { return filePath.c_str(); }
};

// Factory
inline HDEMaterial* hdMaterialCreate(HDEMaterial** outMat) {
    auto* mat = new HDEMaterial();
    if (outMat) *outMat = mat;
    return mat;
}
