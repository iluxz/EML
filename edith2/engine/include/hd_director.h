// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Director Graph System
// Reconstructed from edith.exe RE
//
// The director graph is Haydee's visual scripting system.
// It controls puzzle logic, triggers, sounds, object states, etc.
//
// 34 node classes across categories:
//   Flow Control: Startup, Once, Delay, Timer, Repeat
//   Boolean: ReadBool, WriteBool, ReadInt, WriteInt, AddInt, Enabled, Active
//   Object: Enable, Disable, Locker, Lock, Unlock
//   Trigger: Trigger, Button
//   Audio: Play, GameFX, Stop
//   Spawning: Respawn, Item, Pawn
//   Travel: Travel, Entry
//   Progress: Finish, Achieve
//   Condition: Alive, HasItem, Random2
//   AI: Bot
//   Custom: Custom
//   Misc: Delete
//
// Known bugs fixed:
//   - Duplicate node indexes cause silent link breakage
//   - Deleting nodes leaves dangling links
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>

// ═══════════════════════════════════════════════════════════════
// Node class definitions with descriptions
// ═══════════════════════════════════════════════════════════════

struct NodeClassDef {
    const char* name;
    const char* category;
    const char* description;
    const char* inputs;   // comma-separated
    const char* outputs;  // comma-separated
    const char* props;    // comma-separated
};

const NodeClassDef NODE_CLASSES[] = {
    // ── Flow Control ──
    {"Startup", "Flow Control",
     "Fires once when the map loads. Use this to initialize your puzzle.",
     "", "OnStartup", ""},

    {"Once", "Flow Control",
     "Passes through only the first time. Blocks all subsequent triggers. Essential for one-shot puzzle sequences.",
     "Input", "Output", ""},

    {"Delay", "Flow Control",
     "Waits a random time between minDelay and maxDelay seconds, then fires. Use for timed puzzles.",
     "Input", "Output", "minDelay,maxDelay"},

    {"Timer", "Flow Control",
     "Counts down from a set time. Fires Output when time expires.",
     "Input", "Output", "time"},

    // ── Boolean Logic ──
    {"ReadBool", "Boolean",
     "Reads a boolean variable. Fires True or False based on current value. Use with WriteBool for state machines.",
     "Input", "True,False", "source,default"},

    {"WriteBool", "Boolean",
     "Writes a boolean variable. Used to track puzzle state (keyCollected, doorOpened, etc).",
     "Input", "Output", "target,value"},

    {"ReadInt", "Boolean",
     "Reads an integer variable. Fires True if matches value, False otherwise.",
     "Input", "True,False", "source,value"},

    {"WriteInt", "Boolean",
     "Writes an integer variable. Use for counters (keysFound: 3).",
     "Input", "Output", "target,value"},

    {"AddInt", "Boolean",
     "Adds a value to an integer variable. Use for counting collected items.",
     "Input", "Output", "target,value"},

    {"Enabled", "Boolean",
     "Checks if a target object is enabled. Fires True if enabled, False if disabled.",
     "Input", "True,False", "source"},

    {"Active", "Boolean",
     "Checks if a target object is currently active/visible.",
     "Input", "True,False", "source"},

    // ── Object Control ──
    {"Enable", "Object",
     "Enables or disables a target object. Connect to Enable input to show, Disable input to hide.",
     "Enable,Disable", "Repeat", "target"},

    {"Disable", "Object",
     "Disables a target object. Same as Enable but forces the Disable input.",
     "Input", "Repeat", "target"},

    {"Locker", "Object",
     "Locks/unlocks an object. Locked objects cannot be interacted with.",
     "Lock,Unlock", "Repeat", "target"},

    {"Lock", "Object",
     "Locks a target object. Player cannot interact until unlocked.",
     "Input", "Repeat", "target"},

    {"Unlock", "Object",
     "Unlocks a target object. Allows player interaction.",
     "Input", "Repeat", "target"},

    // ── Triggers ──
    {"Trigger", "Trigger",
     "Fires when a specific trigger volume is touched. Set source to the trigger actor name.",
     "", "OnTouch,OnEnter,OnExit", "source"},

    {"Button", "Trigger",
     "Fires when a button is pressed. Set source to the button actor name.",
     "", "OnInteract", "source"},

    // ── Sound/FX ──
    {"Play", "Audio",
     "Plays a sound. Set target to sound path (Sounds\\Common\\Door.sound).",
     "Play,Stop", "Repeat", "target"},

    {"GameFX", "Audio",
     "Plays a game sound effect. Simpler than Play for common sounds.",
     "Input", "Repeat", "sound"},

    {"Stop", "Audio",
     "Stops a currently playing sound.",
     "Input", "Repeat", "target"},

    // ── Spawning ──
    {"Respawn", "Spawning",
     "Respawns a target object at its spawn point. Used for enemies that should reappear.",
     "Respawn", "Repeat", "target"},

    {"Item", "Spawning",
     "Spawns an item at a location.",
     "Input", "Output", "target"},

    {"Pawn", "Spawning",
     "Spawns a character/pawn.",
     "Input", "Output", "target"},

    // ── Travel ──
    {"Travel", "Travel",
     "Teleports player to another scene. This is how map transitions work.",
     "Input", "Output", "scene,entry,sound,locked,single"},

    {"Entry", "Travel",
     "Represents a spawn/entry point in the map.",
     "", "", ""},

    // ── Progress ──
    {"Finish", "Progress",
     "Marks the puzzle/map as complete. Fire when player solves the puzzle.",
     "Input", "Output", ""},

    {"Achieve", "Progress",
     "Unlocks an achievement/badge.",
     "Input", "Output", "target"},

    // ── Conditions ──
    {"Alive", "Condition",
     "Checks if a target object is alive. Fires True if alive.",
     "Input", "True,False", "source"},

    {"HasItem", "Condition",
     "Checks if player has a specific item.",
     "Input", "True,False", "source"},

    {"Random2", "Condition",
     "50/50 random chance. Fires True or False randomly. Use for random events.",
     "Input", "True,False", ""},

    // ── AI ──
    {"Bot", "AI",
     "Controls an AI bot. Set behavior parameters.",
     "Input", "Output", "target,behavior"},

    // ── Custom ──
    {"Custom", "Custom",
     "Custom node for mod-specific behavior.",
     "Input", "Output", "script"},

    // ── Misc ──
    {"Delete", "Misc",
     "Deletes a target object permanently.",
     "Input", "Repeat", "target"},
};

const int NUM_NODE_CLASSES = sizeof(NODE_CLASSES) / sizeof(NODE_CLASSES[0]);

// ═══════════════════════════════════════════════════════════════
// Director Graph Data Model
// ═══════════════════════════════════════════════════════════════

struct DirectorNode {
    std::string className;     // e.g., "Enable"
    std::string instanceName;  // e.g., "Enable1"
    int index = -1;
    int x = 0, y = 0;
    std::map<std::string, std::string> props;
};

struct DirectorLink {
    int inputNode = -1;
    std::string inputName;
    int outputNode = -1;
    std::string outputName;
};

// ═══════════════════════════════════════════════════════════════
// Director Graph with fixes
// ═══════════════════════════════════════════════════════════════

class DirectorGraph {
public:
    std::vector<DirectorNode> nodes;
    std::vector<DirectorLink> links;

    // ── Node lookup ──
    DirectorNode* FindNode(int index) {
        for (auto& node : nodes) {
            if (node.index == index) return &node;
        }
        return nullptr;
    }

    DirectorNode* FindNodeByName(const std::string& name) {
        for (auto& node : nodes) {
            if (node.instanceName == name) return &node;
        }
        return nullptr;
    }

    // ── Add node ──
    DirectorNode* AddNode(const std::string& className, int x = 0, int y = 0) {
        DirectorNode node;
        node.className = className;
        node.instanceName = className + std::to_string(nodes.size());
        node.index = GetNextIndex();
        node.x = x;
        node.y = y;
        nodes.push_back(node);
        return &nodes.back();
    }

    // ── Add link ──
    bool AddLink(int outputNode, const std::string& outputName,
                 int inputNode, const std::string& inputName)
    {
        // Validate nodes exist
        if (!FindNode(outputNode) || !FindNode(inputNode)) return false;

        DirectorLink link;
        link.outputNode = outputNode;
        link.outputName = outputName;
        link.inputNode = inputNode;
        link.inputName = inputName;
        links.push_back(link);
        return true;
    }

    // ── Remove node and its links (FIX for dangling links) ──
    std::vector<std::string> RemoveNode(int index) {
        std::vector<std::string> changes;

        auto it = std::find_if(nodes.begin(), nodes.end(),
            [index](const DirectorNode& n) { return n.index == index; });
        if (it == nodes.end()) {
            changes.push_back("Node not found");
            return changes;
        }

        std::string desc = it->className + "(" + std::to_string(index) + ")";
        nodes.erase(it);
        changes.push_back("Removed node: " + desc);

        // Remove all links referencing this node
        auto linkIt = links.begin();
        while (linkIt != links.end()) {
            if (linkIt->inputNode == index || linkIt->outputNode == index) {
                changes.push_back("Removed dangling link");
                linkIt = links.erase(linkIt);
            } else {
                ++linkIt;
            }
        }

        return changes;
    }

    // ── Fix duplicate indexes (FIX) ──
    std::vector<std::string> FixDuplicateIndexes() {
        std::vector<std::string> changes;
        std::set<int> used;

        for (auto& node : nodes) {
            if (used.count(node.index)) {
                int oldIndex = node.index;
                int newIndex = 0;
                while (used.count(newIndex)) newIndex++;
                node.index = newIndex;
                changes.push_back("Fixed duplicate index: " + std::to_string(oldIndex) +
                                  " -> " + std::to_string(newIndex));
            }
            used.insert(node.index);
        }
        return changes;
    }

    // ── Fix dangling links (FIX) ──
    std::vector<std::string> FixDanglingLinks() {
        std::vector<std::string> changes;
        std::set<int> valid;
        for (const auto& node : nodes) valid.insert(node.index);

        auto it = links.begin();
        while (it != links.end()) {
            if (valid.count(it->inputNode) == 0 || valid.count(it->outputNode) == 0) {
                changes.push_back("Removed dangling link");
                it = links.erase(it);
            } else {
                ++it;
            }
        }
        return changes;
    }

    // ── Validate ──
    std::vector<std::string> Validate() const {
        std::vector<std::string> issues;
        std::set<int> used;
        std::map<int, int> indexCount;

        for (const auto& node : nodes) {
            indexCount[node.index]++;
            if (indexCount[node.index] > 1) {
                issues.push_back("Duplicate index: " + std::to_string(node.index));
            }
        }

        std::set<int> valid;
        for (const auto& node : nodes) valid.insert(node.index);

        for (const auto& link : links) {
            if (valid.count(link.inputNode) == 0)
                issues.push_back("Link to non-existent node: " + std::to_string(link.inputNode));
            if (valid.count(link.outputNode) == 0)
                issues.push_back("Link from non-existent node: " + std::to_string(link.outputNode));
        }

        return issues;
    }

    // ── Get all fixes ──
    std::vector<std::string> FixAll() {
        std::vector<std::string> all;
        auto c1 = FixDuplicateIndexes();
        all.insert(all.end(), c1.begin(), c1.end());
        auto c2 = FixDanglingLinks();
        all.insert(all.end(), c2.begin(), c2.end());
        return all;
    }

private:
    int GetNextIndex() const {
        std::set<int> used;
        for (const auto& node : nodes) used.insert(node.index);
        int idx = 0;
        while (used.count(idx)) idx++;
        return idx;
    }
};

// ═══════════════════════════════════════════════════════════════
// Node info lookup functions
// ═══════════════════════════════════════════════════════════════

inline const NodeClassDef* GetNodeClassInfo(const std::string& name) {
    for (int i = 0; i < NUM_NODE_CLASSES; i++) {
        if (name == NODE_CLASSES[i].name) return &NODE_CLASSES[i];
    }
    return nullptr;
}

inline std::string GetNodeDescription(const std::string& name) {
    auto* info = GetNodeClassInfo(name);
    return info ? info->description : "Unknown node type: " + name;
}

inline std::vector<std::string> GetNodesByCategory(const std::string& category) {
    std::vector<std::string> result;
    for (int i = 0; i < NUM_NODE_CLASSES; i++) {
        if (category == NODE_CLASSES[i].category) {
            result.push_back(NODE_CLASSES[i].name);
        }
    }
    return result;
}

inline std::vector<std::string> GetAllCategories() {
    std::set<std::string> cats;
    for (int i = 0; i < NUM_NODE_CLASSES; i++) {
        cats.insert(NODE_CLASSES[i].category);
    }
    return std::vector<std::string>(cats.begin(), cats.end());
}

inline bool IsValidNodeClass(const std::string& name) {
    return GetNodeClassInfo(name) != nullptr;
}
