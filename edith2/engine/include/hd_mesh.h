// ═══════════════════════════════════════════════════════════════
// Haydee Engine - Mesh System
// Reconstructed from haydee.dll RE
// Handles HD_CHUNK .mesh format
//
// Format: HD_CHUNK header + fields + vertex data + index data
// Vertex: stride 60 bytes (pos3f + norm3f + uv2f + extra 28 bytes)
// Index: uint32 triangle list or strip
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "hd_types.h"
#include "hd_fileio.h"
#include <vector>
#include <optional>

// ═══════════════════════════════════════════════════════════════
// Vertex structure (interleaved, matches GPU layout)
// ═══════════════════════════════════════════════════════════════

struct HDVertex {
    float position[3];
    float normal[3];
    float uv[2];
    // Extra 28 bytes in file (tangent, color, etc.) - not used for basic rendering
};

// ═══════════════════════════════════════════════════════════════
// HDMesh - loaded mesh data
// ═══════════════════════════════════════════════════════════════

class HDMesh {
public:
    std::vector<HDVertex> vertices;
    std::vector<uint32_t> indices;
    HDBounds bounds;

    // Load from .mesh file (HD_CHUNK format)
    bool LoadFromFile(const wchar_t* path) {
        HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ,
                                   nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        DWORD fileSize = GetFileSize(hFile, nullptr);
        std::vector<uint8_t> data(fileSize);
        DWORD bytesRead = 0;
        ReadFile(hFile, data.data(), fileSize, &bytesRead, nullptr);
        CloseHandle(hFile);

        return ParseHDChunk(data.data(), fileSize);
    }

    // Parse HD_CHUNK binary format
    bool ParseHDChunk(const uint8_t* data, size_t size) {
        if (size < 34) return false;
        if (memcmp(data, "HD_CHUNK", 8) != 0) return false;

        // Header
        uint32_t numFields = *(const uint32_t*)(data + 20);
        uint32_t indexOffset = *(const uint32_t*)(data + 24);

        // Find index buffer by scanning
        auto [idxStart, indices, isStrip] = FindIndexBuffer(data, size, indexOffset);
        if (indices.empty()) return false;

        // Vertex count = max index + 1
        uint32_t vertexCount = 0;
        for (auto idx : indices) {
            if (idx + 1 > vertexCount) vertexCount = idx + 1;
        }
        if (vertexCount == 0) return false;

        // Find vertex data
        const uint32_t VERTEX_STRIDE = 60;
        uint32_t vertexOffset = FindVertexStart(data, size, 76 + numFields * 16,
                                                 idxStart, VERTEX_STRIDE);
        if (vertexOffset == 0) return false;

        // Parse vertices
        vertices.resize(vertexCount);
        bounds = HDBounds();

        for (uint32_t i = 0; i < vertexCount; i++) {
            size_t voff = vertexOffset + (size_t)i * VERTEX_STRIDE;
            if (voff + 32 > size) break;

            const float* f = (const float*)(data + voff);
            HDVertex& v = vertices[i];

            // Sanitize NaN
            for (int j = 0; j < 8; j++) {
                float val = f[j];
                if (!std::isfinite(val)) val = 0.0f;
                ((float*)&v)[j] = val;
            }

            // Normalize normal
            float nx = v.normal[0], ny = v.normal[1], nz = v.normal[2];
            float nLen = sqrtf(nx * nx + ny * ny + nz * nz);
            if (nLen > 1e-8f && nLen < 10.0f) {
                v.normal[0] = nx / nLen;
                v.normal[1] = ny / nLen;
                v.normal[2] = nz / nLen;
            } else {
                v.normal[0] = 0; v.normal[1] = 1; v.normal[2] = 0;
            }

            bounds.Expand({v.position[0], v.position[1], v.position[2]});
        }

        // Convert strip to list if needed
        if (isStrip && indices.size() >= 3) {
            std::vector<uint32_t> listIndices;
            listIndices.reserve((indices.size() - 2) * 3);
            for (size_t i = 0; i < indices.size() - 2; i++) {
                if (i % 2 == 0) {
                    listIndices.push_back(indices[i]);
                    listIndices.push_back(indices[i + 1]);
                    listIndices.push_back(indices[i + 2]);
                } else {
                    listIndices.push_back(indices[i + 1]);
                    listIndices.push_back(indices[i]);
                    listIndices.push_back(indices[i + 2]);
                }
            }
            this->indices = std::move(listIndices);
        } else {
            this->indices = std::move(indices);
        }

        return true;
    }

    // Export to Wavefront OBJ (for debugging)
    bool ExportOBJ(const wchar_t* path) const {
        FILE* f = nullptr;
        _wfopen_s(&f, path, L"w");
        if (!f) return false;

        fprintf(f, "# Haydee mesh export\n");
        fprintf(f, "# Vertices: %zu\n", vertices.size());
        fprintf(f, "# Triangles: %zu\n\n", indices.size() / 3);

        for (const auto& v : vertices) {
            fprintf(f, "v %.6f %.6f %.6f\n", v.position[0], v.position[1], v.position[2]);
        }
        fprintf(f, "\n");
        for (const auto& v : vertices) {
            fprintf(f, "vt %.6f %.6f\n", v.uv[0], v.uv[1]);
        }
        fprintf(f, "\n");
        for (const auto& v : vertices) {
            fprintf(f, "vn %.6f %.6f %.6f\n", v.normal[0], v.normal[1], v.normal[2]);
        }
        fprintf(f, "\n");
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            uint32_t a = indices[i] + 1, b = indices[i + 1] + 1, c = indices[i + 2] + 1;
            fprintf(f, "f %u/%u/%u %u/%u/%u %u/%u/%u\n", a, a, a, b, b, b, c, c, c);
        }

        fclose(f);
        return true;
    }

private:
    // Find index buffer by scanning for valid index sequences
    static std::tuple<uint32_t, std::vector<uint32_t>, bool> FindIndexBuffer(
        const uint8_t* data, size_t size, uint32_t hintOffset)
    {
        uint32_t bestStart = 0;
        size_t bestCount = 0;
        uint32_t bestMaxIdx = 0;

        for (uint32_t start = 0x100; start < size - 4; start += 4) {
            std::vector<uint32_t> indices;
            uint32_t maxIdx = 0;

            for (size_t i = 0; (start + i * 4 + 4) <= size && i < 10000; i++) {
                uint32_t val = *(const uint32_t*)(data + start + i * 4);
                if (i == 0 && val > 10000) break;
                if (val > 100000) break;
                indices.push_back(val);
                if (val > maxIdx) maxIdx = val;
            }

            if (indices.size() > bestCount && maxIdx < 100000) {
                if (maxIdx < indices.size() * 2) {
                    bestStart = start;
                    bestCount = indices.size();
                    bestMaxIdx = maxIdx;
                }
            }
        }

        // Read actual indices
        std::vector<uint32_t> indices;
        for (size_t i = 0; (bestStart + i * 4 + 4) <= size; i++) {
            uint32_t val = *(const uint32_t*)(data + bestStart + i * 4);
            if (val > bestMaxIdx + 1) break;
            indices.push_back(val);
        }

        // Detect strip vs list
        bool isStrip = false;
        if (indices.size() >= 3) {
            size_t seqCount = 0;
            size_t checkLen = (std::min)(size_t(20), indices.size() - 1);
            for (size_t i = 0; i < checkLen; i++) {
                if (indices[i + 1] == indices[i] + 1 || indices[i + 1] == indices[i]) {
                    seqCount++;
                }
            }
            isStrip = seqCount > checkLen * 0.8;
        }

        return {bestStart, indices, isStrip};
    }

    // Find vertex data start
    static uint32_t FindVertexStart(const uint8_t* data, size_t size,
                                     uint32_t searchStart, uint32_t indexOffset,
                                     uint32_t stride)
    {
        for (uint32_t i = searchStart; i < indexOffset - 32; i += 4) {
            const float* f = (const float*)(data + i);

            // Position must be finite and non-zero
            if (!std::isfinite(f[0]) || !std::isfinite(f[1]) || !std::isfinite(f[2])) continue;
            float posMag = sqrtf(f[0]*f[0] + f[1]*f[1] + f[2]*f[2]);
            if (posMag < 0.01f || posMag > 1000.0f) continue;

            // Verify next vertex
            uint32_t nextI = i + stride;
            if (nextI + 32 > size) continue;
            const float* nf = (const float*)(data + nextI);
            if (!std::isfinite(nf[0]) || !std::isfinite(nf[1]) || !std::isfinite(nf[2])) continue;
            float nPosMag = sqrtf(nf[0]*nf[0] + nf[1]*nf[1] + nf[2]*nf[2]);
            if (nPosMag < 0.01f || nPosMag > 1000.0f) continue;

            return i;
        }
        return searchStart;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDMeshInfo - mesh metadata (for save/load)
// ═══════════════════════════════════════════════════════════════

struct HDMeshInfo {
    int width = 0;
    int height = 0;

    bool Save(HDStream* stream) const {
        if (!stream) return false;
        stream->Write(&width, sizeof(int));
        stream->Write(&height, sizeof(int));
        return true;
    }
};

inline HDMesh* hdMeshCreate(HDMeshInfo* info, HDMesh** outMesh) {
    auto* mesh = new HDMesh();
    if (outMesh) *outMesh = mesh;
    return mesh;
}
