#include "voxfab/Scene/Voxel.h"
#include "voxfab/Rendering/OpenGL/GLStaticMesh.h"
#include <memory>
#include <vector>

using namespace VoxfabCore;

void VoxelChunk::BuildMesh() {
    // (size_x * size_y * z) + (y * size_x + x)
    std::vector<float> vbo;
    std::vector<unsigned int> ebo;
    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int y = 0; y < CHUNK_SIZE_Y; y++) {
            for(int x = 0; x < CHUNK_SIZE_X; x++) {

                auto push_point = [&](int quad, int point) {
                    vbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 0] + x);
                    vbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 1] + y);
                    vbo.push_back(VOXEL_VERTICES[(quad * 3 * 4) + (3 * point) + 2] + z);
                };

                auto push_quad = [&](int quad) {

                    unsigned int offset = vbo.size() / 3; // 3 = vertex size

                    push_point(quad, 0);
                    push_point(quad, 1);
                    push_point(quad, 2);
                    push_point(quad, 3);

                    ebo.push_back(offset + 0);
                    ebo.push_back(offset + 1);
                    ebo.push_back(offset + 2);

                    ebo.push_back(offset + 1);
                    ebo.push_back(offset + 2);
                    ebo.push_back(offset + 3);
                };

                // push_quad(0);
                // push_quad(1);
                // push_quad(2);
                // push_quad(3);
                // push_quad(4);
                // push_quad(5);
                
                char bitmask = CreateBitmask(x, y, z);
                // +X
                if(!(bitmask & (1 << VoxelFace::PosX))) { push_quad(VoxelFace::PosX); }
                // -X
                if(!(bitmask & (1 << VoxelFace::NegX))) { push_quad(VoxelFace::NegX); }
                // +Y
                if(!(bitmask & (1 << VoxelFace::PosY))) { push_quad(VoxelFace::PosY); }
                // -Y
                if(!(bitmask & (1 << VoxelFace::NegY))) { push_quad(VoxelFace::NegY); }
                // +Z
                if(!(bitmask & (1 << VoxelFace::PosZ))) { push_quad(VoxelFace::PosZ); }
                // -Z
                if(!(bitmask & (1 << VoxelFace::NegZ))) { push_quad(VoxelFace::NegZ); }
            }    
        }   
    }

    mesh = std::make_unique<GLStaticMesh>(vbo, ebo);
}
char VoxfabCore::VoxelChunk::CreateBitmask(int x, int y, int z) {
    // (size_x * size_y * z) + (y * size_x + x)
    char bitmask = 0;
    
    auto checkNeighbor = [&](int nx, int ny, int nz) {
        unsigned int neighbor = voxels[(CHUNK_SIZE_X * CHUNK_SIZE_Y * nz) + (ny * CHUNK_SIZE_X) + nx];
        return (neighbor != 0);
    };

    // +X
    if(x + 1 > (CHUNK_SIZE_X - 1)) {}
    else { if(checkNeighbor(x + 1, y, z)) { bitmask |= (1 << VoxelFace::PosX); } }
    // -X
    if(x - 1 < 0) {}
    else { if(checkNeighbor(x - 1, y, z)) { bitmask |= (1 << VoxelFace::NegX); } }
    // +Y
    if(y + 1 > (CHUNK_SIZE_Y - 1)) {}
    else { if(checkNeighbor(x, y + 1, z)) { bitmask |= (1 << VoxelFace::PosY); } }
    // -Y
    if(y - 1 < 0) {}
    else { if(checkNeighbor(x, y - 1, z)) { bitmask |= (1 << VoxelFace::NegY); } }
    // +Z
    if(z + 1 > (CHUNK_SIZE_Z - 1)) {}
    else { if(checkNeighbor(x, y, z + 1)) { bitmask |= (1 << VoxelFace::PosZ); } }
    // -Z
    if(z - 1 < 0) {}
    else { if(checkNeighbor(x, y, z - 1)) { bitmask |= (1 << VoxelFace::NegZ); } }

    return bitmask;
}