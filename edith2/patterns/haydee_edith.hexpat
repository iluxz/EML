// ImHex Pattern for Haydee .edith files (HD_DATA_TXT format)
// Text-based format, not binary - but we can still pattern-match key structures

// .edith files are ASCII text with structured sections
// Format: key-value pairs, nested structures

// Key patterns to identify:
// - Actor definitions: "actor <name> { ... }"
// - Component definitions: "component <type> { ... }"
// - Transform data: position, rotation, scale as float3
// - Property assignments: "<key> <value>"

// Since this is text, we'll just define the expected structure
// for documentation purposes

struct EdithHeader {
    char magic[16];         // "HD_DATA_TXT" or similar
    u32 version;            // format version
};

// Text sections follow:
// - Scene definition
// - Actor list
// - Component templates
// - Director graph

// NaN corruption bug: look for "nan" or "inf" in float values
// These should be 0.0 but get corrupted during save
