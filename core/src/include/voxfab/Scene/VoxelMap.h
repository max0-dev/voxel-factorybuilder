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

    struct GenerationScanJob {
        int ox, oz, oy;
        int pos_x, pos_y, pos_z;
        int hadOld;
    };

    template<typename T, typename Mutex = std::mutex>
    class LockedView {
    public:
        LockedView(const T& data, Mutex& mutex) : mLock(mutex), mData(&data) {}

        const T& operator*() const { return *mData; }
        const T* operator->() const { return mData; }
        const T& Get() const { return *mData; }

        auto begin() const { return mData->begin(); }
        auto end() const { return mData->end(); }
        auto size() const { return mData->size(); }
        bool empty() const { return mData->empty(); }

    private:
        std::unique_lock<Mutex> mLock;
        const T* mData;
    };

    class VoxelMap {
    public:
        using ChunkRegister = std::unordered_map<ChunkPos, std::shared_ptr<VoxelChunk>>;
        using ChunkList = std::vector<std::shared_ptr<VoxelChunk>>;

    private:
        ChunkRegister mChunkRegister;
        ChunkList mDrawList;
        mutable std::mutex mDrawListMutex;
        FastNoiseLite mNoise;

        mutable std::mutex mMutex;
        std::condition_variable_any mCV;

        // std::vector<ChunkPos> mRequestedChunks;
        concurrency::concurrent_queue<std::shared_ptr<VoxelChunk>> mGenerationJobs;
        std::vector<std::shared_ptr<VoxelChunk>> mScheduledChunks;
        concurrency::concurrent_queue<std::shared_ptr<VoxelChunk>> mMeshingJobs;
        concurrency::concurrent_queue<std::shared_ptr<VoxelChunk>> mUploadQueue;

        static unsigned int sThreadCount; 
        std::vector<std::jthread> mWorkerThreads;
        void ThreadLoop(std::stop_token t);
        void GenerateChunk(std::shared_ptr<VoxelChunk> chunk);\

        bool InRenderDistance(int x, int y, int z);

        int mCenterX;
        int mCenterY;
        int mCenterZ;
        
        unsigned int mRenderDistance = 16;
        unsigned int mGenerationDistance = 32;
        unsigned int mUnloadDistance = 40;
        
        void GenerateChunksAt(int pos_x, int pos_y, int pos_z, int radius);
        void RenderChunksAt(int pos_x, int pos_y, int pos_z, int radius);
        void UnloadChunksAt(int pos_x, int pos_y, int pos_z, int radius);
        void ProcessScheduledChunks();
        void ProcessUploadQueue();
    public:
        VoxelMap();
        ~VoxelMap();
        
        void OnUpdate();

        LockedView<ChunkList> GetDrawList() const { return { mDrawList, mDrawListMutex }; }
        LockedView<ChunkRegister> GetChunkRegister() const { return { mChunkRegister, mMutex }; }
        LockedView<ChunkList> GetScheduledChunks() const { return { mScheduledChunks, mMutex }; }

        void UpdateCenter(int x, int y, int z);
    };
}