// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Scene System
// Reconstructed from haydee.dll RE
// Handles HD_CHUNK .scene format
//
// Format: HD_CHUNK header + record table + string table + data blocks
// Contains: actors, transforms, components, director graph
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include "hd_data.h"
#include "hd_fileio.h"
#include "hd_mesh.h"
#include "hd_compound.h"
#include "hd_material.h"
#include "hd_director.h"
#include <vector>
#include <string>
#include <map>

// ═══════════════════════════════════════════════════════════════
// Component types
// ═══════════════════════════════════════════════════════════════

enum class ComponentType {
    StaticMesh,
    CSG,
    CSGSolid,
    CSGFill,
    Trigger,
    Sound,
    Sprite,
    PointLight,
    HemiLight,
    AmbientLight,
    PlayerMesh,
    Skeleton,
    Ragdoll,
    Travel,
    Background,
    Fog,
    Container,
    Item,
    Compound,
    Button,
    Reader,
    Entry,
    Socket,
    Climb,
    Water,
    Target,
    Rotation,
    BoolSwitch,
    LockSwitch,
    Decal,
    Motion,
    Poison,
    Save,
    Storage,
    Key,
    EnableSound,
    CascadeLight,
    SkinMesh,
};

// ═══════════════════════════════════════════════════════════════
// Component - base class for all scene components
// ═══════════════════════════════════════════════════════════════

struct SceneComponent {
    ComponentType type;
    std::string name;
    bool enabled = true;
    bool editorOnly = false;

    // Transform (relative to parent actor)
    HDMat4 localTransform;
    HDMat4 freezeTransform;

    // Type-specific data (stored as generic properties)
    std::map<std::string, std::string> properties;

    // Get string property
    std::string GetProp(const std::string& key, const std::string& def = "") const {
        auto it = properties.find(key);
        return it != properties.end() ? it->second : def;
    }

    // Get float property
    float GetFloatProp(const std::string& key, float def = 0.0f) const {
        auto it = properties.find(key);
        if (it == properties.end()) return def;
        return (float)atof(it->second.c_str());
    }

    // Get bool property
    bool GetBoolProp(const std::string& key, bool def = false) const {
        auto it = properties.find(key);
        if (it == properties.end()) return def;
        return it->second == "true";
    }
};

// ═══════════════════════════════════════════════════════════════
// Actor - container for components
// ═══════════════════════════════════════════════════════════════

struct SceneActor {
    std::string type;    // "Actor", "Entry", "Reader", "Button", "Socket"
    std::string name;
    bool enabled = true;
    bool frozen = false;
    bool hidden = false;

    // Transform
    HDMat4 localTransform;
    HDMat4 freezeTransform;

    std::vector<SceneComponent> components;

    // Get component by type
    SceneComponent* GetComponent(ComponentType type) {
        for (auto& comp : components) {
            if (comp.type == type) return &comp;
        }
        return nullptr;
    }

    // Get component by name
    SceneComponent* GetComponentByName(const std::string& name) {
        for (auto& comp : components) {
            if (comp.name == name) return &comp;
        }
        return nullptr;
    }
};

// ═══════════════════════════════════════════════════════════════
// Scene - complete scene data
// ═══════════════════════════════════════════════════════════════

class HDScene {
public:
    std::string name;
    std::vector<SceneActor> actors;
    DirectorGraph director;

    // Load from .scene file (HD_CHUNK format)
    bool LoadFromFile(const wchar_t* path) {
        auto data = hdStreamFileRead(path);
        if (!data) return false;

        long size = data->Size();
        std::vector<uint8_t> buffer(size);
        data->Read(buffer.data(), size);
        data->Close();
        delete data;

        return ParseHDChunk(buffer.data(), size);
    }

    // Load from .edith file (HD_DATA_TXT format)
    bool LoadFromEdith(const wchar_t* path) {
        HDData root;
        if (!root.LoadFromFile(path)) return false;
        return ParseEdith(&root);
    }

    // Parse HD_CHUNK binary format
    bool ParseHDChunk(const uint8_t* data, size_t size) {
        if (size < 34) return false;
        if (memcmp(data, "HD_CHUNK", 8) != 0) return false;

        // Read scene name from header
        char nameBuf[8] = {};
        memcpy(nameBuf, data + 28, 6);
        name = nameBuf;

        // Find record table (actors)
        // Records are 48 bytes each, starting after header
        size_t pos = 76;
        while (pos + 48 <= size) {
            const uint8_t* rec = data + pos;
            char typeBuf[8] = {};
            memcpy(typeBuf, rec, 7);
            std::string type = typeBuf;

            if (type != "Actor" && type != "Entry" && type != "Reader" &&
                type != "Button" && type != "Socket") {
                pos++;
                continue;
            }

            // Read data offset
            uint32_t dataOffset = *(const uint32_t*)(rec + 0x24);

            SceneActor actor;
            actor.type = type;
            actor.name = type + std::to_string(actors.size());
            actors.push_back(actor);

            pos += 48;
        }

        return true;
    }

    // Parse .edith text format
    bool ParseEdith(HDData* root) {
        auto* content = root->Locate("content");
        if (!content) return false;

        // Parse actors
        for (auto* node = content->GetHead(); node; node = node->GetNext()) {
            std::string nodeName = node->GetName();

            // Check if this is an actor type
            if (nodeName == "Actor" || nodeName == "Entry" || nodeName == "Reader" ||
                nodeName == "Button" || nodeName == "Socket")
            {
                // Actor name is in the node's value or first child
                SceneActor actor;
                actor.type = nodeName;

                // Try to get name from properties
                actor.name = node->ReadName("name", nodeName.c_str());

                // Parse transform
                HDFloat3 localW = node->ReadFloat3("localw");
                // ... (full transform parsing)

                actors.push_back(actor);
            }
        }

        return true;
    }

    // Find actor by name
    SceneActor* FindActor(const std::string& name) {
        for (auto& actor : actors) {
            if (actor.name == name) return &actor;
        }
        return nullptr;
    }

    // Get actor count by type
    int CountByType(const std::string& type) const {
        int count = 0;
        for (const auto& actor : actors) {
            if (actor.type == type) count++;
        }
        return count;
    }
};

// Factory
inline HDScene* hdSceneCreate(HDScene** outScene) {
    auto* scene = new HDScene();
    if (outScene) *outScene = scene;
    return scene;
}
