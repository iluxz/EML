// ImHex Pattern for Haydee .compound files (HD_COMPOUND)
// Shape records: 84 bytes each
// Layout: size3f (12) + rotation3x3f (36) + position3f (12) + extra24 (24) = 84 bytes

struct CompoundShape {
    f32 size[3];            // width, height, depth (12 bytes)
    f32 rotation[3][3];     // 3x3 rotation matrix (36 bytes)
    f32 position[3];        // X, Y, Z (12 bytes)
    u8  extra[24];          // material, flags, etc. (24 bytes)
}; // 84 bytes total

struct CompoundHeader {
    char magic[8];          // "HD_COMPOUND" or similar
    u32 version;            // format version
    u32 shapeCount;         // number of shapes
    u32 dataSize;           // total data size
    u32 reserved[8];        // padding
};

// Read header
CompoundHeader header @ 0x00;

// Read shapes
CompoundShape shapes[header.shapeCount] @ sizeof(CompoundHeader);

// Example: Door32x32 should have shape size = [32, 32, 4]
// Example: Door32x64 should have shape size = [32, 64, 4]
