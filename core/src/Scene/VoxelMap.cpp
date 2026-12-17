#include "glm/ext/matrix_transform.hpp"
#include "voxfab/Scene/Voxel.h"
#include "voxfab/Scene/VoxelMap.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <float.h>
#include <memory>
#include <mutex>
#include <sys/stat.h>
#include <thread>
#include <vector>

using namespace VoxfabCore;

unsigned int VoxelMap::sThreadCount = std::thread::hardware_concurrency() - 1;

void VoxelMap::GenerateChunk(std::shared_ptr<VoxelChunk> chunk) {

    int chunk_x, chunk_y, chunk_z;
    UnpackData(chunk->worldPos, &chunk_x, &chunk_y, &chunk_z);

    // if((int)(chunk_y * CHUNK_SIZE_Y) > 5) {
    //     chunk->generationFlags |= GenerationFlag::Empty;
    //     return;
    // }

    // if((int)(chunk_y * CHUNK_SIZE_Y) < -15) {
    //     chunk->generationFlags |= GenerationFlag::Full;
    //     chunk->voxels.fill(1);
    //     return;
    // }

    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int x = 0; x < CHUNK_SIZE_X; x++) {
            int world_x = x + (chunk_x * CHUNK_SIZE_X);
            int world_z = z + (chunk_z * CHUNK_SIZE_Z);
            float height = (mNoise.GetNoise((float)world_x, (float)world_z) * 20) - 15;
            for(int y = 0; y < CHUNK_SIZE_Y; y++) {
                int world_y = y + (chunk_y * CHUNK_SIZE_Y);

                chunk->voxels[GetVoxelIndex(x, y, z)] = (world_y < height) ? 1 : 0;
            }
        }
    }
}
bool VoxfabCore::VoxelMap::InRenderDistance(int x, int y, int z) { 
    bool insideX = (x >= mCenterX - (int)mRenderDistance && x < mCenterX + (int)mRenderDistance);
    bool insideY = (y >= mCenterY - (int)mRenderDistance && y < mCenterY + (int)mRenderDistance);
    bool insideZ = (z >= mCenterZ - (int)mRenderDistance && z < mCenterZ + (int)mRenderDistance);
    return insideX && insideY && insideZ;
}
void VoxfabCore::VoxelMap::UpdateCenter(int x, int y, int z) {
    std::lock_guard<std::mutex> lock(mMutex);
    mCenterX = x;
    mCenterY = y;
    mCenterZ = z;
}
void VoxfabCore::VoxelMap::GenerateChunksAt(int pos_x, int pos_y, int pos_z, int radius) {
    // static int last_x;
    // static int last_y;
    // static int last_z;

    // if((last_x == pos_x) && (last_y == pos_y) && (last_z == pos_z)) { return; }

    // last_x = pos_x;
    // last_y = pos_y;
    // last_z = pos_z;
    
    // std::lock_guard<std::mutex> lock(mMutex);
    // for(int z = -radius; z < radius; z++) {
    //     for(int y = -radius; y < radius; y++) {
    //         for(int x = -radius; x < radius; x++) {
    //             int world_x = pos_x + x;
    //             int world_y = pos_y + y;
    //             int world_z = pos_z + z;
    //             uint64_t packedData = PackData(world_x, world_y, world_z);

    //             auto it = mChunkRegister.find(packedData);
    //             if(it == mChunkRegister.end()) {
    //                 auto chunk = std::make_shared<VoxelChunk>();
    //                 chunk->worldPos = packedData;
    //                 mChunkRegister.insert({packedData, chunk});
    //                 mGenerationJobs.push(chunk);
    //                 mCV.notify_one();
    //             }
    //         }
    //     } 
    // }

    
    static int last_x;
    static int last_y;
    static int last_z;
    
    static bool first = true;
    bool hadOld = !first;

    if(first) {
        last_x = pos_x;
        last_y = pos_y;
        last_z = pos_z;
        first = false;
    }
    else {
        if((last_x == pos_x) && (last_y == pos_y) && (last_z == pos_z)) { return; }
    }
    
    int ox = last_x;
    int oy = last_y;
    int oz = last_z;
    
    last_x = pos_x;
    last_y = pos_y;
    last_z = pos_z;
    
    auto isInside = [&](int a, int b) {
        return (a >= b - radius && a < b + radius) && hadOld;
    };
    
    std::lock_guard<std::mutex> lock(mMutex);
    auto loadChunk = [&](int x, int y, int z) {                                
        uint64_t packedData = PackData(x, y, z);
        
        auto it = mChunkRegister.find(packedData);
        if(it == mChunkRegister.end()) {
            auto chunk = std::make_shared<VoxelChunk>();
            chunk->worldPos = packedData;
            mChunkRegister.insert({packedData, chunk});
            mGenerationJobs.push(chunk);
            // mCV.notify_one();
        }
    };

    // if(ox != pos_x) {
        for(int x = pos_x - radius; x < pos_x + radius; x++) {
            if(isInside(x, ox)) { continue; }
            for(int z = pos_z - radius; z < pos_z + radius; z++) {
                for(int y = pos_y - radius; y < pos_y + radius; y++) {
                    loadChunk(x, y, z);
                }
            }
        }
    // }

    // if(oy != pos_y) {
        for(int y = pos_y - radius; y < pos_y + radius; y++) {
            if(isInside(y, oy)) { continue; }
            for(int x = pos_x - radius; x < pos_x + radius; x++) {
                if(!isInside(x, ox)) { continue; }
                for(int z = pos_z - radius; z < pos_z + radius; z++) {
                        loadChunk(x, y, z);
                    }
                }
        }
    // }

    // if(oz != pos_z) {
        for(int z = pos_z - radius; z < pos_z + radius; z++) {
            if(isInside(z, oz)) { continue; }
            for(int y = pos_y - radius; y < pos_y + radius; y++) {
                if(!isInside(y, oy)) { continue; }
                for(int x = pos_x - radius; x < pos_x + radius; x++) {
                    if(!isInside(x, ox)) { continue; }
                    loadChunk(x, y, z);
                }
            }
        }
    // }
    mCV.notify_all();
}
void VoxfabCore::VoxelMap::RenderChunksAt(int pos_x, int pos_y, int pos_z, int radius) {
    
    static int last_x;
    static int last_y;
    static int last_z;
    static bool first = true;

    bool moved = !((last_x == pos_x) && (last_y == pos_y) && (last_z == pos_z));

    if(first) {
        last_x = pos_x;
        last_y = pos_y;
        last_z = pos_z;
        first = false;
    }
    // else {
    //     if(!moved) { return; }
    // }

    last_x = pos_x;
    last_y = pos_y;
    last_z = pos_z;

    std::scoped_lock lock(mMutex, mDrawListMutex);
    if(moved) {
        std::erase_if(mDrawList, [&](const std::shared_ptr<VoxelChunk>& chunk) {
            int x, y, z;
            UnpackData(chunk->worldPos, &x, &y, &z);
    
            int dist_x = abs(x - pos_x);
            int dist_y = abs(y - pos_y);
            int dist_z = abs(z - pos_z);
    
            if(dist_x > radius || dist_y > radius || dist_z > radius) {
                chunk->state &= ~ChunkState::Drawn;
                chunk->ReleaseMesh();
                return true;
            } else {
                return false;
            }
        });        
    }

    for(int z = -radius; z < radius; z++) {
        for(int y = -radius; y < radius; y++) {
            for(int x = -radius; x < radius; x++) {
                int world_x = pos_x + x;
                int world_y = pos_y + y;
                int world_z = pos_z + z;
                uint64_t packedData = PackData(world_x, world_y, world_z);
                
                if(mChunkRegister.find(packedData) == mChunkRegister.end()) { continue; }
                        
                auto chunk = mChunkRegister[packedData];
                uint8_t& s = chunk->state;
                if(!(s & ChunkState::Generated)) { continue; }

                if(s & ChunkState::Meshed) {
                    if(!(s & ChunkState::Drawn) && chunk->mesh) {
                        mDrawList.push_back(chunk);
                        s |= ChunkState::Drawn;
                    }
                } else if(!(s & ChunkState::Scheduled)) {
                    mScheduledChunks.push_back(chunk);
                    s |= ChunkState::Scheduled;
                }
            }
        } 
    }
}
void VoxfabCore::VoxelMap::UnloadChunksAt(int pos_x, int pos_y, int pos_z,
int radius) {

    static int last_x;
    static int last_y;
    static int last_z;
    static bool first = true;

    if(first) {
        last_x = pos_x;
        last_y = pos_y;
        last_z = pos_z;
        first = false;
    }
    else {
        if((last_x == pos_x) && (last_y == pos_y) && (last_z == pos_z)) { return; }
    }
    
    int ox = last_x;
    int oy = last_y;
    int oz = last_z;
    // ox = last_x;
    // oy = last_y;
    // oz = last_z;
    
    bool hadOld = !first;
    auto isInside = [&](int a, int b) {
        return (a >= b - radius && a < b + radius) && hadOld;
    };

    last_x = pos_x;
    last_y = pos_y;
    last_z = pos_z;

    bool removeScheduled = false;

    auto unloadChunk = [&](int x, int y, int z) {
        std::lock_guard<std::mutex> lock(mMutex);
        auto it_c = mChunkRegister.find(PackData(x, y, z));
        if(it_c == mChunkRegister.end()) { return; }

        auto chunk = it_c->second;
        // if unload dist is out of render dist, this shouldn't happen
        if(chunk->state & ChunkState::Scheduled) {
            removeScheduled = true;
        }

        mChunkRegister.erase(it_c);
    };

    // if(ox != pos_x) {
        for(int x = ox - radius; x < ox + radius; x++) {
            if(isInside(x, pos_x)) { continue; }
            for(int z = oz - radius; z < oz + radius; z++) {
                for(int y = oy - radius; y < oy + radius; y++) {
                    unloadChunk(x, y, z);
                }
            }
        }
    // }

    // if(oy != pos_y) {
        for(int y = oy - radius; y < oy + radius; y++) {
            if(isInside(y, pos_y)) { continue; }
            for(int x = ox - radius; x < ox + radius; x++) {
                if(!isInside(x, pos_x)) { continue; }
                for(int z = oz - radius; z < oz + radius; z++) {
                        unloadChunk(x, y, z);
                    }
                }
        }
    // }

    // if(oz != pos_z) {
        for(int z = oz - radius; z < oz + radius; z++) {
            if(isInside(z, pos_z)) { continue; }
            for(int y = oy - radius; y < oy + radius; y++) {
                if(!isInside(y, pos_y)) { continue; }
                for(int x = ox - radius; x < ox + radius; x++) {
                    if(!isInside(x, pos_x)) { continue; }
                    unloadChunk(x, y, z);
                }
            }
        }
    // }

    if(removeScheduled) {
        std::lock_guard<std::mutex> lock(mMutex);
        std::erase_if(mScheduledChunks, [&](const std::shared_ptr<VoxelChunk>& chunk) {
            return chunk.use_count() == 1;
        });
    }

    // for(int z = radius_start; z < radius_end; z++) {
    //     for(int y = radius_start; y < radius_end; y++) {
    //         for(int x = radius_start; x < radius_end; x++) {
    //             int world_x = pos_x + x;
    //             int world_y = pos_y + y;
    //             int world_z = pos_z + z;
    //             uint64_t packedData = PackData(world_x, world_y, world_z);
                
    //             auto it_c = mChunkRegister.find(packedData);
    //             if(it_c == mChunkRegister.end()) { continue; }

    //             auto chunk = it_c->second;
    //             // if unload dist is out of render dist, this shouldn't happen
    //             if(chunk->state & ChunkState::Drawn) {
    //                 auto it = std::ranges::find(mDrawList, chunk);
    //                 if(it != mDrawList.end()) {
    //                     mDrawList.erase(it);
    //                 }
    //             }
    //             if(chunk->state & ChunkState::Scheduled) {
    //                 auto it = std::ranges::find(mScheduledChunks, chunk);
    //                 if(it != mScheduledChunks.end()) {
    //                     mScheduledChunks.erase(it);
    //                 }
    //             }

    //             mChunkRegister.erase(it_c);
    //         }
    //     }
    // }

    // for(int z = -radius_end; z < -radius_start; z++) {
    //     for(int y = -radius_end; y < -radius_start; y++) {
    //         for(int x = -radius_end; x < -radius_start; x++) {
    //             int world_x = pos_x + x;
    //             int world_y = pos_y + y;
    //             int world_z = pos_z + z;
    //             uint64_t packedData = PackData(world_x, world_y, world_z);
                
    //             auto it = mChunkRegister.find(packedData);
    //             if(it == mChunkRegister.end()) { continue; }

    //             auto chunk = it->second;
    //             // if unload dist is out of render dist, this shouldn't happen
    //             if(chunk->state & ChunkState::Drawn) {
    //                 auto it = std::ranges::find(mDrawList, chunk);
    //                 if(it != mDrawList.end()) {
    //                     mDrawList.erase(it);
    //                 }
    //             }
    //             if(chunk->state & ChunkState::Scheduled) {
    //                 auto it = std::ranges::find(mScheduledChunks, chunk);
    //                 if(it != mScheduledChunks.end()) {
    //                     mScheduledChunks.erase(it);
    //                 }
    //             }

    //             mChunkRegister.erase(it);
    //         }
    //     }
    // }

    // std::erase_if(mChunkRegister, [&](const auto& pair){
    //     int x, y, z;

    //     auto& [pos, chunk] = pair;

    //     UnpackData(pos, &x, &y, &z);

    //     int dist_x = abs(x - pos_x);
    //     int dist_y = abs(y - pos_y);
    //     int dist_z = abs(z - pos_z);

    //     if (dist_x > radius || dist_y > radius || dist_z > radius) { return true; }
    //     return false;
    // });
}

void VoxfabCore::VoxelMap::ProcessScheduledChunks() {
    std::lock_guard<std::mutex> lock(mMutex);
    std::erase_if(mScheduledChunks, [&](const std::shared_ptr<VoxelChunk>& chunk) {
        int x, y, z;
        UnpackData(chunk->worldPos, &x, &y, &z);

        auto checkNeighbor = [&](int px, int py, int pz) {
            // if( it == mChunkRegister.end()) {
            //     return false;
            // }
            // return true;
            auto it = mChunkRegister.find(PackData(px, py, pz));
            if(it != mChunkRegister.end()) {
                if(it->second->state & ChunkState::Generated) {
                    return true;
                }
            }
            return false;
        };

        if(!checkNeighbor(x + 1, y, z)) { return false; }
        chunk->n_chunks[VFace::PX] = mChunkRegister[PackData(x + 1, y, z)];
        if(!checkNeighbor(x - 1, y, z)) { return false; }
        chunk->n_chunks[VFace::NX] = mChunkRegister[PackData(x - 1, y, z)];

        if(!checkNeighbor(x, y + 1, z)) { return false; }
        chunk->n_chunks[VFace::PY] = mChunkRegister[PackData(x, y + 1, z)];
        if(!checkNeighbor(x, y - 1, z)) { return false; }
        chunk->n_chunks[VFace::NY] = mChunkRegister[PackData(x, y - 1, z)];

        if(!checkNeighbor(x, y, z + 1)) { return false; }
        chunk->n_chunks[VFace::PZ] = mChunkRegister[PackData(x, y, z + 1)];
        if(!checkNeighbor(x, y, z - 1)) { return false; }
        chunk->n_chunks[VFace::NZ] = mChunkRegister[PackData(x, y, z - 1)];

        mMeshingJobs.push(chunk);
        mCV.notify_one();
        return true;
    });
}
void VoxfabCore::VoxelMap::ProcessUploadQueue() {
    while (!mUploadQueue.empty()) {
        if (std::shared_ptr<VoxelChunk> chunk; mUploadQueue.try_pop(chunk)) {
            // std::lock_guard<std::mutex> lock(mMutex);
            chunk->UploadMesh();
            chunk->state &= ~ChunkState::Scheduled;
            chunk->state |= ChunkState::Meshed;
            // if(chunk->mesh) {
            //     std::lock_guard<std::mutex> lock(mDrawListMutex);
            //     mDrawList.push_back(chunk);
            // }
        }
    }
}

void VoxfabCore::VoxelMap::ThreadLoop(std::stop_token t) {
    while (!t.stop_requested()) {
        {
            std::unique_lock<std::mutex> lock(mMutex);
            mCV.wait(lock, t, [&]() { return (!mGenerationJobs.empty() || !mMeshingJobs.empty()); });
        }

        if(std::shared_ptr<VoxelChunk> chunk; mGenerationJobs.try_pop(chunk)) {
            
            int x, y, z;
            UnpackData(chunk->worldPos, &x, &y, &z);
            chunk->modelMatrix = glm::translate(glm::identity<glm::mat4>(), glm::vec3(x * (int)CHUNK_SIZE_X, y * (int)CHUNK_SIZE_Y, z * (int)CHUNK_SIZE_Z));
            GenerateChunk(chunk);
            chunk->state |= ChunkState::Generated;
            if(InRenderDistance(x, y, z)) {
                std::lock_guard<std::mutex> lock(mMutex);
                
                if(!(chunk->generationFlags & GenerationFlag::Empty)) {
                    mScheduledChunks.push_back(chunk);
                    chunk->state |= ChunkState::Scheduled;
                }
            }
        }

        if(std::shared_ptr<VoxelChunk> job; mMeshingJobs.try_pop(job)) {
            std::lock_guard<std::mutex> lock(job->mMutex);
            job->BuildMesh();
            mUploadQueue.push(job);
        }
    }
}
VoxelMap::VoxelMap() {
    
    mNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    for (int i = 0; i < VoxelMap::sThreadCount; i++) {
        mWorkerThreads.emplace_back([this](std::stop_token t) { ThreadLoop(t); });
    }
}
VoxfabCore::VoxelMap::~VoxelMap() {
    for(auto& thread : mWorkerThreads) { thread.request_stop(); }
    mWorkerThreads.clear();
}
void VoxfabCore::VoxelMap::OnUpdate() {
    GenerateChunksAt(mCenterX, mCenterY, mCenterZ, mGenerationDistance);
	RenderChunksAt(mCenterX, mCenterY, mCenterZ, mRenderDistance);
	UnloadChunksAt(mCenterX, mCenterY, mCenterZ, mUnloadDistance);
	ProcessScheduledChunks();
    ProcessUploadQueue();
}