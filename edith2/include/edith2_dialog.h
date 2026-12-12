// Edith 2 - Confirmation Dialog System
// Instead of auto-fixing, asks the user first.
// "Edith does not support this and will break your map, Fix?"
//
// Also: Director graph node descriptions

#pragma once
#include <string>
#include <vector>
#include <map>
#include <functional>

namespace Edith2 {

// ═══════════════════════════════════════════════════════════════
// Confirmation Dialog
// ═══════════════════════════════════════════════════════════════

enum class FixResult {
    Yes,    // User wants to fix
    No,     // User wants to keep as-is (will likely break)
    Cancel  // User wants to abort the operation entirely
};

struct FixRequest {
    std::string title;       // e.g., "Invalid Actor Name"
    std::string message;     // e.g., "Actor 'Grate-2' contains a hyphen."
    std::string detail;      // e.g., "This will crash the director graph parser on load."
    std::string fixDesc;     // e.g., "Rename to 'Grate2'"
    bool isCritical;         // true = will definitely break, false = might break
};

// Callback type for showing dialog
// In real implementation, this shows a Win32 dialog box
using DialogCallback = std::function<FixResult(const FixRequest&)>;

class FixDialog {
public:
    // Set the dialog callback (in real app, this shows actual UI)
    static void SetCallback(DialogCallback cb) {
        s_callback = std::move(cb);
    }
    
    // Ask user about a fix
    static FixResult Ask(const FixRequest& request) {
        if (s_callback) {
            return s_callback(request);
        }
        
        // Default: no callback set, return Yes (auto-fix for testing)
        return FixResult::Yes;
    }
    
    // Batch ask: collect all issues, show one dialog
    static FixResult AskBatch(const std::string& title, const std::vector<std::string>& issues) {
        if (issues.empty()) return FixResult::Yes;
        
        FixRequest req;
        req.title = title;
        req.isCritical = true;
        
        std::string msg = "Found " + std::to_string(issues.size()) + " issue(s):\n\n";
        for (size_t i = 0; i < issues.size() && i < 10; i++) {
            msg += "  - " + issues[i] + "\n";
        }
        if (issues.size() > 10) {
            msg += "  ... and " + std::to_string(issues.size() - 10) + " more\n";
        }
        msg += "\nFix these issues?";
        
        req.message = msg;
        req.fixDesc = "Auto-fix all issues";
        
        return Ask(req);
    }

private:
    static DialogCallback s_callback;
};

// Static member definition (put in .cpp)
// DialogCallback FixDialog::s_callback = nullptr;

// ═══════════════════════════════════════════════════════════════
// Pre-save validator with dialogs
// ═══════════════════════════════════════════════════════════════

class PreSaveValidator {
public:
    // Validate content before save, asking user about fixes
    // Returns: true = proceed with save, false = abort
    static bool ValidateWithDialog(const std::string& content) {
        std::vector<std::string> issues;
        
        // Check for NaN
        if (content.find("-nan(ind)") != std::string::npos ||
            content.find("nan(ind)") != std::string::npos) {
            issues.push_back("NaN values in vertex data (from degenerate triangles)");
        }
        
        // Check for hyphens in names
        // (simplified - real impl would parse properly)
        size_t pos = 0;
        while ((pos = content.find("Actor ", pos)) != std::string::npos) {
            size_t nameStart = pos + 6;
            size_t nameEnd = content.find_first_of(" \t\r\n{", nameStart);
            if (nameEnd != std::string::npos) {
                std::string name = content.substr(nameStart, nameEnd - nameStart);
                if (name.find('-') != std::string::npos) {
                    issues.push_back("Actor '" + name + "' contains hyphen (will crash)");
                }
                if (!name.empty() && !isalpha((unsigned char)name[0])) {
                    issues.push_back("Actor '" + name + "' starts with non-letter (won't load)");
                }
            }
            pos = nameStart;
        }
        
        if (issues.empty()) return true;
        
        // Ask user
        FixResult result = FixDialog::AskBatch("Save Validation", issues);
        
        switch (result) {
            case FixResult::Yes:
                return true;  // proceed (caller should apply fixes)
            case FixResult::No:
                return true;  // proceed anyway (user accepts risk)
            case FixResult::Cancel:
                return false; // abort save
        }
        return false;
    }
};

// ═══════════════════════════════════════════════════════════════
// Director Graph Node Descriptions
// ═══════════════════════════════════════════════════════════════

struct NodeInfo {
    std::string className;
    std::string description;
    std::string category;
    std::vector<std::string> inputs;   // input port names
    std::vector<std::string> outputs;  // output port names
    std::vector<std::string> props;    // property names
};

const std::map<std::string, NodeInfo> NODE_DATABASE = {
    // ── Flow Control ──
    {"Startup", {
        "Fires once when the map loads. Use this to initialize your puzzle.",
        "Flow Control",
        {},                          // no inputs
        {"OnStartup"},               // outputs
        {}
    }},
    {"Once", {
        "Passes through only the first time. Blocks all subsequent triggers. "
        "Essential for one-shot puzzle sequences.",
        "Flow Control",
        {"Input"},
        {"Output"},
        {}
    }},
    {"Delay", {
        "Waits a random time between minDelay and maxDelay seconds, then fires. "
        "Use for timed puzzles or creating tension.",
        "Flow Control",
        {"Input"},
        {"Output"},
        {"minDelay", "maxDelay"}
    }},
    {"Timer", {
        "Counts down from a set time. Fires Output when time expires.",
        "Flow Control",
        {"Input"},
        {"Output"},
        {"time"}
    }},
    {"Repeat", {
        "Fires Output repeatedly at set intervals while Input is active.",
        "Flow Control",
        {"Input"},
        {"Output"},
        {"interval"}
    }},
    
    // ── Boolean Logic ──
    {"ReadBool", {
        "Reads a boolean variable. Fires True or False output based on current value. "
        "Use with WriteBool to create state machines.",
        "Boolean",
        {"Input"},
        {"True", "False"},
        {"source", "default"}
    }},
    {"WriteBool", {
        "Writes a boolean variable. Set value to true or false. "
        "Used to track puzzle state (e.g., 'keyCollected', 'doorOpened').",
        "Boolean",
        {"Input"},
        {"Output"},
        {"target", "value"}
    }},
    {"ReadInt", {
        "Reads an integer variable. Compares against value. "
        "Fires True if match, False otherwise.",
        "Boolean",
        {"Input"},
        {"True", "False"},
        {"source", "value"}
    }},
    {"WriteInt", {
        "Writes an integer variable. Use for counters (e.g., 'keysFound: 3').",
        "Boolean",
        {"Input"},
        {"Output"},
        {"target", "value"}
    }},
    {"AddInt", {
        "Adds a value to an integer variable. Use for counting collected items.",
        "Boolean",
        {"Input"},
        {"Output"},
        {"target", "value"}
    }},
    {"Enabled", {
        "Checks if a target object is enabled. Fires True if enabled, False if disabled.",
        "Boolean",
        {"Input"},
        {"True", "False"},
        {"source"}
    }},
    {"Active", {
        "Checks if a target object is currently active/visible.",
        "Boolean",
        {"Input"},
        {"True", "False"},
        {"source"}
    }},
    
    // ── Object Control ──
    {"Enable", {
        "Enables or disables a target object. Connect to Disable input to hide, "
        "Enable input to show. Used for revealing/hiding puzzle elements.",
        "Object",
        {"Enable", "Disable"},
        {"Repeat"},
        {"target"}
    }},
    {"Disable", {
        "Disables a target object. Same as Enable but forces the Disable input.",
        "Object",
        {"Input"},
        {"Repeat"},
        {"target"}
    }},
    {"Locker", {
        "Locks/unlocks an object. Locked objects can't be interacted with.",
        "Object",
        {"Lock", "Unlock"},
        {"Repeat"},
        {"target"}
    }},
    {"Lock", {
        "Locks a target object. Player can't interact until unlocked.",
        "Object",
        {"Input"},
        {"Repeat"},
        {"target"}
    }},
    {"Unlock", {
        "Unlocks a target object. Allows player interaction.",
        "Object",
        {"Input"},
        {"Repeat"},
        {"target"}
    }},
    
    // ── Triggers ──
    {"Trigger", {
        "Fires when a specific trigger volume is touched. "
        "Set source to the trigger actor name.",
        "Trigger",
        {},
        {"OnTouch", "OnEnter", "OnExit"},
        {"source"}
    }},
    {"Button", {
        "Fires when a button is pressed. Set source to the button actor name.",
        "Trigger",
        {},
        {"OnInteract"},
        {"source"}
    }},
    
    // ── Sound/FX ──
    {"Play", {
        "Plays a sound. Set target to the sound path (e.g., 'Sounds\\Common\\Door.sound').",
        "Audio",
        {"Play", "Stop"},
        {"Repeat"},
        {"target"}
    }},
    {"GameFX", {
        "Plays a game sound effect. Simpler than Play for common sounds.",
        "Audio",
        {"Input"},
        {"Repeat"},
        {"sound"}
    }},
    {"Stop", {
        "Stops a currently playing sound.",
        "Audio",
        {"Input"},
        {"Repeat"},
        {"target"}
    }},
    
    // ── Spawning ──
    {"Respawn", {
        "Respawns a target object at its spawn point. "
        "Used for enemies that should reappear.",
        "Spawning",
        {"Respawn"},
        {"Repeat"},
        {"target"}
    }},
    {"Item", {
        "Spawns an item at a location.",
        "Spawning",
        {"Input"},
        {"Output"},
        {"target"}
    }},
    {"Pawn", {
        "Spawns a character/pawn.",
        "Spawning",
        {"Input"},
        {"Output"},
        {"target"}
    }},
    
    // ── Travel ──
    {"Travel", {
        "Teleports player to another scene. Set scene and entry targets. "
        "This is how map transitions work.",
        "Travel",
        {"Input"},
        {"Output"},
        {"scene", "entry", "sound", "locked", "single"}
    }},
    {"Entry", {
        "Represents a spawn/entry point in the map.",
        "Travel",
        {},
        {},
        {}
    }},
    
    // ── Progress ──
    {"Finish", {
        "Marks the puzzle/map as complete. Fire this when the player solves the puzzle.",
        "Progress",
        {"Input"},
        {"Output"},
        {}
    }},
    {"Achieve", {
        "Unlocks an achievement/badge.",
        "Progress",
        {"Input"},
        {"Output"},
        {"target"}
    }},
    
    // ── Conditions ──
    {"Alive", {
        "Checks if a target object is alive. Fires True if alive.",
        "Condition",
        {"Input"},
        {"True", "False"},
        {"source"}
    }},
    {"HasItem", {
        "Checks if player has a specific item.",
        "Condition",
        {"Input"},
        {"True", "False"},
        {"source"}
    }},
    {"Random2", {
        "50/50 random chance. Fires True or False randomly. "
        "Use for random events.",
        "Condition",
        {"Input"},
        {"True", "False"},
        {}
    }},
    
    // ── AI ──
    {"Bot", {
        "Controls an AI bot. Set behavior parameters.",
        "AI",
        {"Input"},
        {"Output"},
        {"target", "behavior"}
    }},
    
    // ── Custom ──
    {"Custom", {
        "Custom node for mod-specific behavior.",
        "Custom",
        {"Input"},
        {"Output"},
        {"script"}
    }},
    
    // ── Misc ──
    {"Delete", {
        "Deletes a target object permanently.",
        "Misc",
        {"Input"},
        {"Repeat"},
        {"target"}
    }},
};

// Get info for a node class
inline const NodeInfo* GetNodeInfo(const std::string& className) {
    auto it = NODE_DATABASE.find(className);
    if (it != NODE_DATABASE.end()) {
        return &it->second;
    }
    return nullptr;
}

// Get description for a node class
inline std::string GetNodeDescription(const std::string& className) {
    auto* info = GetNodeInfo(className);
    if (info) return info->description;
    return "Unknown node type: " + className;
}

// Get all node classes for a category
inline std::vector<std::string> GetNodesByCategory(const std::string& category) {
    std::vector<std::string> result;
    for (const auto& [name, info] : NODE_DATABASE) {
        if (info.category == category) {
            result.push_back(name);
        }
    }
    return result;
}

// Get all categories
inline std::vector<std::string> GetAllCategories() {
    std::set<std::string> cats;
    for (const auto& [name, info] : NODE_DATABASE) {
        cats.insert(info.category);
    }
    return std::vector<std::string>(cats.begin(), cats.end());
}

} // namespace Edith2
