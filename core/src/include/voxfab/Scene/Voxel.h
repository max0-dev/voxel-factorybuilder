#pragma once
#include "voxfab/Rendering/OpenGL/GLStaticMesh.h"
#include "voxfab/Scene/Voxel.h"
#include <array>
#include <memory>

namespace VoxfabCore {
    constexpr unsigned int CHUNK_SIZE_X = 16;
    constexpr unsigned int CHUNK_SIZE_Y = 16;
    constexpr unsigned int CHUNK_SIZE_Z = 16;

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
    enum VoxelFace {
        PosX = 0,
        NegX,
        PosY,
        NegY,
        PosZ,
        NegZ
    };
    
    struct VoxelChunk {
        std::array<unsigned int, CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z> voxels;
        int worldX = 0;
        int worldY = 0;
        std::unique_ptr<GLStaticMesh> mesh;
        void BuildMesh();
        char CreateBitmask(int x, int y, int z);
    };
}