#include "voxfab/Scene/Voxel.h"
#include "voxfab/Rendering/OpenGL/GLStaticMesh.h"
#include <bit>
#include <cstdint>
#include <memory>

using namespace VoxfabCore;

void VoxfabCore::UnpackData(uint64_t data, int *x, int *y, int *z) {
    *x = (int16_t)(data >> 32);
    *y = (int16_t)((data >> 16) & (0xFFFF));
    *z = (int16_t)(data & (0xFFFF));
}

uint64_t VoxfabCore::PackData(int x, int y, int z) {
    uint64_t packed;
    packed = ((uint64_t)(uint16_t)x << 32);
    packed |= ((uint64_t)(uint16_t)y << 16);
    packed |= (uint16_t)z;
    return packed;
}

unsigned int VoxfabCore::GetVoxelIndex(int x, int y, int z) {
    // (size_x * size_y * z) + (y * size_x + x)
    return (CHUNK_SIZE_X * CHUNK_SIZE_Y * z) + (y * CHUNK_SIZE_X + x);
}

void VoxelChunk::BuildMesh() {
    auto push_point = [&](int quad, int point, int x, int y , int z) {
        mVbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 0] + x);
        mVbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 1] + y);
        mVbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 2] + z);
    };

    auto push_quad = [&](int quad, int x, int y, int z) {

        unsigned int offset = mVbo.size() / 3; // 3 = vertex size

        push_point(quad, 0, x, y, z);
        push_point(quad, 1, x, y, z);
        push_point(quad, 2, x, y, z);
        push_point(quad, 3, x, y, z);

        mEbo.push_back(offset + 0);
        mEbo.push_back(offset + 1);
        mEbo.push_back(offset + 2);

        mEbo.push_back(offset + 0);
        mEbo.push_back(offset + 2);
        mEbo.push_back(offset + 3);
    };

    mVbo.clear();
    mEbo.clear();

    std::array<uint32_t, CHUNK_SIZE_Z * CHUNK_SIZE_Y> rows_x;
    std::array<uint32_t, CHUNK_SIZE_X * CHUNK_SIZE_Z> rows_y;
    std::array<uint32_t, CHUNK_SIZE_X * CHUNK_SIZE_Y> rows_z;

    rows_x.fill(0);
    rows_y.fill(0);
    rows_z.fill(0);

    auto px = n_chunks[VFace::PX].lock();
    auto nx = n_chunks[VFace::NX].lock();

    auto py = n_chunks[VFace::PY].lock();
    auto ny = n_chunks[VFace::NY].lock();

    auto pz = n_chunks[VFace::PZ].lock();
    auto nz = n_chunks[VFace::NZ].lock();

    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int y = 0; y < CHUNK_SIZE_Y; y++) {
            for(int x = 0; x < CHUNK_SIZE_X; x++) {
                // Neighboring voxels
                uint32_t bit_nx = (nx->voxels[GetVoxelIndex(CHUNK_SIZE_X - 1, y, z)] != 0);
                rows_x[(y * CHUNK_SIZE_Z) + z] |= bit_nx;

                uint32_t bit_px = (px->voxels[GetVoxelIndex(0, y, z)] != 0) << ((CHUNK_SIZE_X + 2) - 1);
                rows_x[(y * CHUNK_SIZE_Z) + z] |= bit_px;

                uint32_t bit_ny = (ny->voxels[GetVoxelIndex(x, CHUNK_SIZE_Y - 1, z)] != 0);
                rows_y[(z * CHUNK_SIZE_X) + x] |= bit_ny;

                uint32_t bit_py = (py->voxels[GetVoxelIndex(x, 0, z)] != 0) << ((CHUNK_SIZE_Y + 2) - 1);
                rows_y[(z * CHUNK_SIZE_X) + x] |= bit_py;

                uint32_t bit_nz = (nz->voxels[GetVoxelIndex(x, y, CHUNK_SIZE_Z - 1)] != 0);
                rows_z[(y * CHUNK_SIZE_X) + x] |= bit_nz;

                uint32_t bit_pz = (pz->voxels[GetVoxelIndex(x, y, 0)] != 0) << ((CHUNK_SIZE_Z + 2) - 1);
                rows_z[(y * CHUNK_SIZE_X) + x] |= bit_pz;

                uint32_t voxel_bit = (voxels[GetVoxelIndex(x, y, z)] != 0);

                rows_x[(y * CHUNK_SIZE_Z) + z] |= voxel_bit << (x + 1);
                rows_y[(z * CHUNK_SIZE_X) + x] |= voxel_bit << (y + 1);
                rows_z[(y * CHUNK_SIZE_X) + x] |= voxel_bit << (z + 1);
            }
        }
    }

    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int y = 0; y < CHUNK_SIZE_Y; y++) {
            uint32_t row = rows_x[(y * CHUNK_SIZE_Z) + z];
            uint32_t pfaces = row & ~(row >> 1);
            uint32_t nfaces = row & ~(row << 1);

            uint32_t pmask = (pfaces >> 1) & 0xFFFF;
            uint32_t nmask = (nfaces >> 1) & 0xFFFF;

            while (pmask != 0) {
                int i = std::countr_zero(pmask);
                push_quad(VFace::PX, i, y, z);
                pmask &= pmask - 1;
            }

            while (nmask != 0) {
                int i = std::countr_zero(nmask);
                push_quad(VFace::NX, i, y, z);
                nmask &= nmask - 1;
            }
        }
    }

    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int x = 0; x < CHUNK_SIZE_X; x++) {
            uint32_t row = rows_y[(z * CHUNK_SIZE_X) + x];
            uint32_t pfaces = row & ~(row >> 1);
            uint32_t nfaces = row & ~(row << 1);

            uint32_t pmask = (pfaces >> 1) & 0xFFFF;
            uint32_t nmask = (nfaces >> 1) & 0xFFFF;

            while (pmask != 0) {
                int i = std::countr_zero(pmask);
                push_quad(VFace::PY, x, i, z);
                pmask &= pmask - 1;
            }

            while (nmask != 0) {
                int i = std::countr_zero(nmask);
                push_quad(VFace::NY, x, i, z);
                nmask &= nmask - 1;
            }
        }
    }

    for(int y = 0; y < CHUNK_SIZE_Y; y++) {
        for(int x = 0; x < CHUNK_SIZE_X; x++) {
            uint32_t row = rows_z[(y * CHUNK_SIZE_X) + x];
            uint32_t pfaces = row & ~(row >> 1);
            uint32_t nfaces = row & ~(row << 1);

            uint32_t pmask = (pfaces >> 1) & 0xFFFF;
            uint32_t nmask = (nfaces >> 1) & 0xFFFF;

            while (pmask != 0) {
                int i = std::countr_zero(pmask);
                push_quad(VFace::PZ, x, y, i);
                pmask &= pmask - 1;
            }

            while (nmask != 0) {
                int i = std::countr_zero(nmask);
                push_quad(VFace::NZ, x, y, i);
                nmask &= nmask - 1;
            } 
        }
    }
}

void VoxelChunk::UploadMesh() {
    if(mVbo.empty() || mEbo.empty()) { return; }
    mesh = std::make_unique<GLStaticMesh>(mVbo, mEbo);
    mVbo.clear();
    mEbo.clear();
}
void VoxfabCore::VoxelChunk::ReleaseMesh() {
    mesh.release();
    state &= ~ChunkState::Meshed;
    state &= ~ChunkState::Scheduled;
}