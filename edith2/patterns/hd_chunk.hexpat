// ImHex Pattern for Haydee HD_CHUNK format (.scene, .pack)
// Based on RE from Ghidra + binary analysis
// Magic: "HD_CHUNK" (8 bytes), version 0, records are 48 bytes with embedded names

struct HDChunkHeader {
    char magic[8];          // "HD_CHUNK"
    u32 version;            // 0
    u32 recordCount;        // number of records
    u32 dataSize;           // total data size in bytes
}; // 20 bytes

struct HDChunkRecord {
    u32 field1;             // ID or offset (varies)
    u32 field2;             // ID or offset (varies)
    char name[8];           // embedded name string (null-terminated, padded to 8)
    u8  pad[24];            // zeros/pad
    u32 field3;             // usually 10 (0x0A)
    u32 field4;             // usually 0
}; // 48 bytes

// Read header
HDChunkHeader header @ 0x00;

// Read records (48 bytes each, starting after20-byte header)
HDChunkRecord records[header.recordCount] @ 0x14;
