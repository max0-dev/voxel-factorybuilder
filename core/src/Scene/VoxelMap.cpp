#include "glm/ext/matrix_transform.hpp"
#include "voxfab/Scene/Voxel.h"
#include "voxfab/Scene/VoxelMap.h"
#include <cstdint>
#include <float.h>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace VoxfabCore;

unsigned int VoxelMap::sThreadCount = std::thread::hardware_concurrency() - 1;

void VoxelMap::GenerateChunk(std::shared_ptr<VoxelChunk> chunk) {
    for(int z = 0; z < CHUNK_SIZE_Z; z++) {
        for(int y = 0; y < CHUNK_SIZE_Y; y++) {
            for(int x = 0; x < CHUNK_SIZE_X; x++) {
                int chunk_x, chunk_y, chunk_z;
                UnpackData(chunk->worldPos, &chunk_x, &chunk_y, &chunk_z);
                int world_x = x + (chunk_x * CHUNK_SIZE_X);
                int world_y = y + (chunk_y * CHUNK_SIZE_Y);
                int world_z = z + (chunk_z * CHUNK_SIZE_Z);

                float height = (mNoise.GetNoise((float)world_x, (float)world_z) * 1.5) - 15;
                chunk->voxels[GetVoxelIndex(x, y, z)] = (world_y < height) ? 1 : 0;

            }
        }
    }
}
void VoxfabCore::VoxelMap::GenerateChunksAt(int pos_x, int pos_y, int pos_z, int radius) {
    std::lock_guard<std::mutex> lock(mMutex);
    for(int z = -radius/2; z < radius/2; z++) {
        for(int y = -radius/2; y < radius/2; y++) {
        for(int x = -radius/2; x < radius/2; x++) {
            int world_x = pos_x + x;
            int world_y = pos_y + y;
            int world_z = pos_z + z;
            uint64_t packedData = PackData(world_x, world_y, world_z);
            // auto it = std::ranges::find(, PackData(world_x, world_y, world_z));
            // if(mCh.find(PackData(world_x, world_y, world_z)) == mChunkMap.end()) {
            // GenerationJob job{ world_x, world_y, world_z };
            // mGenerationQueue.push(job);
            // mCV.notify_one();
            // }
            auto it = std::ranges::find(mRequestedChunks, packedData);
            if(it == mRequestedChunks.end() && mChunkRegister.find(packedData) == mChunkRegister.end()) {
                mGenerationJobs.push(packedData);
                mRequestedChunks.push_back(packedData);
                mCV.notify_one();
            }
        }
        } 
    }
}
void VoxfabCore::VoxelMap::ProcessScheduledChunks() {
    std::lock_guard<std::mutex> lock(mMutex);
    std::erase_if(mScheduledChunks, [&](const std::shared_ptr<VoxelChunk>& chunk) {
        int x, y, z;
        UnpackData(chunk->worldPos, &x, &y, &z);

        auto checkNeighbor = [&](int px, int py, int pz) {
            if(mChunkRegister.find(PackData(px, py, pz)) == mChunkRegister.end()) {
                return false;
            }
            return true;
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
            chunk->UploadMesh();
            if(chunk->mesh) { mDrawList.push_back(chunk); }
        }
    }
}

void VoxfabCore::VoxelMap::ThreadLoop(std::stop_token t) {
    while (!t.stop_requested()) {
        {
            std::unique_lock<std::mutex> lock(mMutex);
            mCV.wait(lock, t, [&]() { return (!mGenerationJobs.empty() || !mMeshingJobs.empty()); });
        }

        if(uint64_t job; mGenerationJobs.try_pop(job)) {
            auto chunk = std::make_shared<VoxelChunk>();
            int x, y, z;
            UnpackData(job, &x, &y, &z);
            chunk->worldPos = job;
            chunk->modelMatrix = glm::translate(glm::identity<glm::mat4>(), glm::vec3(x * (int)CHUNK_SIZE_X, y * (int)CHUNK_SIZE_Y, z * (int)CHUNK_SIZE_Z));
            GenerateChunk(chunk);
            {
                std::lock_guard<std::mutex> lock(mMutex);
                mChunkRegister.insert({job, chunk});
                auto it = std::ranges::find(mRequestedChunks, job);
                if(it != mRequestedChunks.end()) { mRequestedChunks.erase(it); }
                mScheduledChunks.push_back(chunk);
            }
        }

        if(std::shared_ptr<VoxelChunk> job; mMeshingJobs.try_pop(job)) {
            std::lock_guard<std::mutex> lock(mMutex);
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