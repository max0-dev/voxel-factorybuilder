#pragma once
#include "voxfab/Rendering/OpenGL/GLStaticMesh.h"
#include <array>
#include <cstdint>
#include <memory>
#include <glm/glm.hpp>
#include <mutex>

namespace VoxfabCore {
    constexpr unsigned int CHUNK_SIZE_X = 16;
    constexpr unsigned int CHUNK_SIZE_Y = 16;
    constexpr unsigned int CHUNK_SIZE_Z = 16;

    enum VFace {
        PX = 0,
        NX,
        PY,
        NY,
        PZ,
        NZ
    };

    constexpr float VOXEL_VERTICES[] = {
        // +X (Right)
        1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 1.0f,

        // -X (Left)
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 1.0f, 1.0f,
        0.0f, 1.0f, 0.0f,

        // +Y (Top)
        0.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f,

        // -Y (Bottom)
        0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,

        // +Z (Front)
        0.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        0.0f, 1.0f, 1.0f,

        // -Z (Back)
        1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
    };

    enum ChunkState : uint8_t {
        Generated = 1 << 0,
        Meshed = 1 << 1,
        Drawn = 1 << 2,
        Scheduled = 1 << 3
    };

    enum GenerationFlag : uint8_t {
        Empty = 1 << 0,
        Full = 1 << 1
    };

    uint64_t PackData(int x, int y, int z);
    void UnpackData(uint64_t data, int* x, int* y, int* z);
    unsigned int GetVoxelIndex(int x, int y, int z);

    struct VoxelChunk {
        std::mutex mMutex;
        std::array<uint32_t, CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z> voxels;
        glm::mat4 modelMatrix;
        uint64_t worldPos;
        std::array<std::weak_ptr<VoxelChunk>, 6> n_chunks;

        std::unique_ptr<GLStaticMesh> mesh;
        std::vector<float> mVbo;
        std::vector<unsigned int> mEbo;

        uint8_t state;
        uint8_t generationFlags;

        void BuildMesh();
        void UploadMesh();
        void ReleaseMesh();
    };
}