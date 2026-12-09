#pragma once
#include "Voxel.h"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <stop_token>
#include <thread>
#include <unordered_map>
#include <vector>
#include "fmt/base.h"
#include "voxfab/external/FastNoise.h"
#include <concurrent_queue.h>
#include <mutex>

namespace VoxfabCore {
    using ChunkPos = uint64_t;
    
    class VoxelMap {
    private:
        std::unordered_map<ChunkPos, std::shared_ptr<VoxelChunk>> mChunkRegister;
        std::vector<std::shared_ptr<VoxelChunk>> mDrawList;
        FastNoiseLite mNoise;

        std::mutex mMutex;
        std::condition_variable_any mCV;

        std::vector<ChunkPos> mRequestedChunks;
        concurrency::concurrent_queue<ChunkPos> mGenerationJobs;
        std::vector<std::shared_ptr<VoxelChunk>> mScheduledChunks;
        concurrency::concurrent_queue<std::shared_ptr<VoxelChunk>> mMeshingJobs;
        concurrency::concurrent_queue<std::shared_ptr<VoxelChunk>> mUploadQueue;

        static unsigned int sThreadCount; 
        std::vector<std::jthread> mWorkerThreads;
        void ThreadLoop(std::stop_token t);
    public:
        VoxelMap();
        ~VoxelMap();

        const std::vector<std::shared_ptr<VoxelChunk>>& GetDrawList() const { return mDrawList; }

        void GenerateChunk(std::shared_ptr<VoxelChunk> chunk);
        void GenerateChunksAt(int pos_x, int pos_y, int pos_z, int radius);
        void ProcessScheduledChunks();
        void ProcessUploadQueue();
    };
}