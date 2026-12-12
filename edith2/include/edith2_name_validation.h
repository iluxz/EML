// Edith 2 - Name Validation
// Fixes: Hyphens in actor names crash director graph parser
//        Non-letter first character causes load refusal
//
// Original bug: Director graph parser doesn't handle hyphens or
// non-alpha starting characters in identifiers.
//
// Fix: Validate all names on input, auto-sanitize on load.

#pragma once
#include <string>
#include <regex>
#include <algorithm>
#include <cctype>

namespace Edith2 {

// ═══════════════════════════════════════════════════════════════
// Name Validator
// ═══════════════════════════════════════════════════════════════

class NameValidator {
public:
    // Valid identifier: starts with letter, then letters/digits/underscores
    static bool IsValidName(const std::string& name) {
        if (name.empty()) return false;
        if (!std::isalpha((unsigned char)name[0])) return false;
        
        for (size_t i = 1; i < name.size(); i++) {
            char c = name[i];
            if (!std::isalnum((unsigned char)c) && c != '_') {
                return false;
            }
        }
        return true;
    }
    
    // Check for hyphens specifically (common mistake)
    static bool HasHyphen(const std::string& name) {
        return name.find('-') != std::string::npos;
    }
    
    // Sanitize a name: remove invalid characters, ensure starts with letter
    static std::string SanitizeName(const std::string& name) {
        std::string result;
        result.reserve(name.size());
        
        // Replace hyphens and other invalid chars with underscore
        for (size_t i = 0; i < name.size(); i++) {
            char c = name[i];
            if (std::isalnum((unsigned char)c) || c == '_') {
                result += c;
            } else if (c == '-' || c == '.' || c == ' ') {
                result += '_'; // Common replacements
            }
            // Other chars are dropped
        }
        
        // Ensure starts with a letter
        if (result.empty()) {
            result = "Unnamed";
        } else if (!std::isalpha((unsigned char)result[0])) {
            result = "A" + result;
        }
        
        return result;
    }
    
    // Validate and report all issues in a name
    static std::vector<std::string> ValidateName(const std::string& name) {
        std::vector<std::string> issues;
        
        if (name.empty()) {
            issues.push_back("Name is empty");
            return issues;
        }
        
        if (!std::isalpha((unsigned char)name[0])) {
            issues.push_back("Name '" + name + "' starts with non-letter (will cause load failure)");
        }
        
        if (HasHyphen(name)) {
            issues.push_back("Name '" + name + "' contains hyphen (will cause crash)");
        }
        
        for (size_t i = 0; i < name.size(); i++) {
            char c = name[i];
            if (!std::isalnum((unsigned char)c) && c != '_' && c != '.') {
                issues.push_back("Name '" + name + "' contains invalid character '" + std::string(1, c) + "'");
                break;
            }
        }
        
        return issues;
    }
    
    // Batch validate all names in a .edith file content
    static std::vector<std::string> ValidateEdithNames(const std::string& content) {
        std::vector<std::string> issues;
        
        // Find actor/component names: pattern is "Type Name" at start of line
        // e.g., "Actor MyActor", "Entry SpawnPoint", "Reader Check1"
        std::regex namePattern(R"((?:Actor|Entry|Reader|Button|Socket)\s+([A-Za-z0-9_.\-]+))");
        auto begin = std::sregex_iterator(content.begin(), content.end(), namePattern);
        auto end = std::sregex_iterator();
        
        for (auto it = begin; it != end; ++it) {
            std::string name = (*it)[1].str();
            auto nameIssues = ValidateName(name);
            for (const auto& issue : nameIssues) {
                issues.push_back(issue);
            }
        }
        
        // Also check director graph source/target references
        std::regex refPattern(R"((?:source|target)\s+([A-Za-z0-9_.\-]+)\s*;)");
        auto refBegin = std::sregex_iterator(content.begin(), content.end(), refPattern);
        
        for (auto it = refBegin; it != end; ++it) {
            std::string name = (*it)[1].str();
            if (HasHyphen(name)) {
                issues.push_back("Director reference '" + name + "' contains hyphen");
            }
        }
        
        return issues;
    }
    
    // Auto-fix all names in .edith content
    // Returns fixed content and list of changes made
    static std::pair<std::string, std::vector<std::string>> AutoFixEdithNames(const std::string& content) {
        std::string result = content;
        std::vector<std::string> changes;
        
        // Fix actor/component declarations
        std::regex namePattern(R"((Actor|Entry|Reader|Button|Socket)\s+([A-Za-z0-9_.\-]+))");
        
        std::string::iterator searchStart = result.begin();
        std::smatch match;
        
        while (std::regex_search(searchStart, result.end(), match, namePattern)) {
            std::string type = match[1].str();
            std::string name = match[2].str();
            std::string fixedName = SanitizeName(name);
            
            if (fixedName != name) {
                changes.push_back("'" + name + "' -> '" + fixedName + "'");
                
                // Replace in result
                size_t matchPos = match.position(0) + (searchStart - result.begin());
                size_t nameOffset = match.position(2) - match.position(0);
                size_t nameLen = match.length(2);
                
                result.replace(matchPos + nameOffset, nameLen, fixedName);
                
                // Adjust search start
                searchStart = result.begin() + matchPos + fixedName.size();
            } else {
                searchStart = match.suffix().first;
            }
        }
        
        return {result, changes};
    }
};

} // namespace Edith2
