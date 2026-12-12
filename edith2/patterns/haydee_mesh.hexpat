// ImHex Pattern for Haydee .mesh files
// Stride: 60 bytes per vertex
// Layout: pos3f (12) + norm3f (12) + uv2f (8) + extra28 (28) = 60 bytes
// Index buffer found by scanning for valid index patterns

struct MeshVertex {
    f32 position[3];    // X, Y, Z (12 bytes)
    f32 normal[3];      // NX, NY, NZ (12 bytes)
    f32 uv[2];          // U, V (8 bytes)
    u8  extra[28];      // tangent, binormal, color, etc. (28 bytes)
}; // 60 bytes total

struct MeshHeader {
    u32 magic;          // mesh magic number
    u32 version;        // format version
    u32 vertexCount;    // number of vertices
    u32 indexCount;     // number of indices
    u32 stride;         // vertex stride (60)
    u32 reserved[10];   // padding
};

// Try to read header - adjust offset based on actual file
MeshHeader header @ 0x00;

// Validate stride
// expected stride is 60

// Read vertices
MeshVertex vertices[header.vertexCount] @ sizeof(MeshHeader);

// Index buffer follows vertices (may need scanning to find exact offset)
// Indices are u32 triangles
// u32 indices[header.indexCount] @ sizeof(MeshHeader) + header.vertexCount * header.stride;
