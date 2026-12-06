#pragma once
#include "voxfab/Rendering/OpenGL/GLHandle.h"

namespace VoxfabCore {
    class GLStreamingTexture {
      private:
        GLHandle<GLTextureDestructor> mTexture;
        GLHandle<GLFrameBufferDestructor> mReadFBO;
        int mWidth;
        int mHeight;

      public:
        GLStreamingTexture(int width, int height);
    };
} // namespace VoxfabCore
