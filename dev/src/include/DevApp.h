#pragma once
#include "voxfab/App/App.h"
#include "voxfab/Rendering/OpenGL/GLShader.h"
#include "voxfab/Scene/FreeLook3D.h"
#include "voxfab/Scene/VoxelMap.h"

namespace VoxfabDev {
    class DevApp : public VoxfabCore::App {
    private:
        void Update(double dt) override;
        void Render() override;
        void RenderScene();
        void RenderUI();
        VoxfabCore::GLShader mVoxelShader;
        VoxfabCore::FreeLook3D mCamera;

        VoxfabCore::VoxelMap mVoxelMap;
    public:
        DevApp();
        ~DevApp();
    };
}