#pragma once

#include "voxfab/Rendering/OpenGL/GLElementBufferObject.h"
#include "voxfab/Rendering/OpenGL/GLVertexBufferObject.h"
#include "voxfab/Rendering/OpenGL/GLVertexArrayObject.h"
#include <assimp/mesh.h>
#include <span>
namespace VoxfabCore {
    class GLStaticMesh {
      private:
        GLVertexBufferObject mVBO;
        GLElementBufferObject mEBO;
        GLVertexArrayObject mVAO;

      public:
        GLStaticMesh(const aiMesh* mesh);
        GLStaticMesh(const std::span<float>& vertices, const std::span<unsigned int>& indices);

        bool IsValid() const { return mEBO.GetCount() > 0; }
        const GLVertexBufferObject& GetVBO() const { return mVBO; }
        const GLElementBufferObject& GetEBO() const { return mEBO; }
        const GLVertexArrayObject& GetVAO() const { return mVAO; }
    };
} // namespace VoxfabCore
