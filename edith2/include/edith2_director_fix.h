// Edith 2 - Director Graph Fixes
// Fixes: Duplicate node indexes cause silent link breakage
//        Deleting nodes doesn't clean up links (dangling references)
//
// Original bug: Links reference nodes by index, not by name.
// Duplicate indexes cause misrouting. Deleted nodes leave ghost links.
//
// Fix: Auto-assign unique indexes, auto-cleanup dangling links.

#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <sstream>

namespace Edith2 {

// ═══════════════════════════════════════════════════════════════
// Director Graph Model
// ═══════════════════════════════════════════════════════════════

struct DirectorNode {
    std::string className;    // e.g., "Enable", "ReadBool", "Once"
    std::string instanceName; // e.g., "Enable1", "ReadBool2"
    int index = -1;
    int x = 0, y = 0;
    std::map<std::string, std::string> properties; // source, target, sound, etc.
};

struct DirectorLink {
    int inputNode = -1;   // target node index
    std::string inputName; // e.g., "Input", "Enable", "Play"
    int outputNode = -1;  // source node index
    std::string outputName; // e.g., "OnStartup", "True", "Output"
};

struct DirectorGraph {
    std::vector<DirectorNode> nodes;
    std::vector<DirectorLink> links;
    
    // ═══════════════════════════════════════════════════════════
    // Fix 1: Ensure all node indexes are unique
    // ═══════════════════════════════════════════════════════════
    std::vector<std::string> FixDuplicateIndexes() {
        std::vector<std::string> changes;
        std::set<int> usedIndexes;
        
        for (size_t i = 0; i < nodes.size(); i++) {
            int originalIndex = nodes[i].index;
            
            if (usedIndexes.count(nodes[i].index)) {
                // Find next available index
                int newIndex = 0;
                while (usedIndexes.count(newIndex)) newIndex++;
                
                nodes[i].index = newIndex;
                changes.push_back(
                    "Node " + std::to_string(i) + " (" + nodes[i].className + "): " +
                    "duplicate index " + std::to_string(originalIndex) +
                    " -> " + std::to_string(newIndex)
                );
                
                // Update any links referencing the old index
                // (But if there are duplicates, links are already ambiguous)
            }
            
            usedIndexes.insert(nodes[i].index);
        }
        
        return changes;
    }
    
    // ═══════════════════════════════════════════════════════════
    // Fix 2: Remove dangling links (links to non-existent nodes)
    // ═══════════════════════════════════════════════════════════
    std::vector<std::string> FixDanglingLinks() {
        std::vector<std::string> changes;
        std::set<int> validIndexes;
        
        for (const auto& node : nodes) {
            validIndexes.insert(node.index);
        }
        
        // Remove links referencing non-existent nodes
        auto it = links.begin();
        while (it != links.end()) {
            bool dangling = false;
            
            if (validIndexes.count(it->inputNode) == 0) {
                changes.push_back(
                    "Removed link: " + std::to_string(it->outputNode) +
                    "." + it->outputName + " -> " +
                    std::to_string(it->inputNode) + "." + it->inputName +
                    " (input node doesn't exist)"
                );
                dangling = true;
            }
            
            if (validIndexes.count(it->outputNode) == 0) {
                changes.push_back(
                    "Removed link: " + std::to_string(it->outputNode) +
                    "." + it->outputName + " -> " +
                    std::to_string(it->inputNode) + "." + it->inputName +
                    " (output node doesn't exist)"
                );
                dangling = true;
            }
            
            if (dangling) {
                it = links.erase(it);
            } else {
                ++it;
            }
        }
        
        return changes;
    }
    
    // ═══════════════════════════════════════════════════════════
    // Fix 3: Validate all links reference valid node indexes
    // ═══════════════════════════════════════════════════════════
    std::vector<std::string> ValidateLinks() {
        std::vector<std::string> issues;
        std::map<int, size_t> indexToNode;
        
        for (size_t i = 0; i < nodes.size(); i++) {
            indexToNode[nodes[i].index] = i;
        }
        
        for (const auto& link : links) {
            if (indexToNode.find(link.inputNode) == indexToNode.end()) {
                issues.push_back(
                    "Link input references non-existent node index " +
                    std::to_string(link.inputNode)
                );
            }
            if (indexToNode.find(link.outputNode) == indexToNode.end()) {
                issues.push_back(
                    "Link output references non-existent node index " +
                    std::to_string(link.outputNode)
                );
            }
        }
        
        return issues;
    }
    
    // ═══════════════════════════════════════════════════════════
    // Fix 4: Remove nodes by index and clean up their links
    // ═══════════════════════════════════════════════════════════
    std::vector<std::string> RemoveNode(int nodeIndex) {
        std::vector<std::string> changes;
        
        // Find and remove the node
        auto nodeIt = std::find_if(nodes.begin(), nodes.end(),
            [nodeIndex](const DirectorNode& n) { return n.index == nodeIndex; });
        
        if (nodeIt == nodes.end()) {
            changes.push_back("Node index " + std::to_string(nodeIndex) + " not found");
            return changes;
        }
        
        std::string nodeDesc = nodeIt->className + "(" + std::to_string(nodeIndex) + ")";
        nodes.erase(nodeIt);
        changes.push_back("Removed node: " + nodeDesc);
        
        // Remove all links referencing this node
        auto linkIt = links.begin();
        while (linkIt != links.end()) {
            if (linkIt->inputNode == nodeIndex || linkIt->outputNode == nodeIndex) {
                changes.push_back(
                    "Removed dangling link: " +
                    std::to_string(linkIt->outputNode) + "." + linkIt->outputName +
                    " -> " + std::to_string(linkIt->inputNode) + "." + linkIt->inputName
                );
                linkIt = links.erase(linkIt);
            } else {
                ++linkIt;
            }
        }
        
        return changes;
    }
    
    // ═══════════════════════════════════════════════════════════
    // Run all fixes
    // ═══════════════════════════════════════════════════════════
    std::vector<std::string> FixAll() {
        std::vector<std::string> allChanges;
        
        auto changes1 = FixDuplicateIndexes();
        allChanges.insert(allChanges.end(), changes1.begin(), changes1.end());
        
        auto changes2 = FixDanglingLinks();
        allChanges.insert(allChanges.end(), changes2.begin(), changes2.end());
        
        auto issues = ValidateLinks();
        allChanges.insert(allChanges.end(), issues.begin(), issues.end());
        
        return allChanges;
    }
};

// ═══════════════════════════════════════════════════════════════
// Known valid node classes (34 total)
// ═══════════════════════════════════════════════════════════════

const std::set<std::string> VALID_NODE_CLASSES = {
    "Enable", "Disable", "Once", "Startup", "Delay",
    "ReadBool", "WriteBool", "ReadInt", "WriteInt", "AddInt",
    "Trigger", "Button", "Play", "GameFX", "Locker", "Lock", "Unlock",
    "Finish", "Custom", "Achieve", "Delete", "Alive", "HasItem",
    "Active", "Random2", "Bot", "Timer", "Pawn", "Item",
    "Travel", "Respawn", "Entry", "Stop", "Enabled"
};

// Validate a node class name
inline bool IsValidNodeClass(const std::string& className) {
    return VALID_NODE_CLASSES.count(className) > 0;
}

// Get list of all valid node classes
inline std::vector<std::string> GetValidNodeClasses() {
    return std::vector<std::string>(VALID_NODE_CLASSES.begin(), VALID_NODE_CLASSES.end());
}

} // namespace Edith2
