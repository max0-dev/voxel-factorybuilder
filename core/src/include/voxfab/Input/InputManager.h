#pragma once
#include <glm/glm.hpp>
#include <voxfab/Input/Keys.h>
#include <voxfab/Input/Mouse.h>

namespace VoxfabCore {
    class InputManager {
      private:
        static InputManager& instance() {
            static InputManager sInstance;
            return sInstance;
        }

      public:
        static bool IsKeyDown(Key key);
        static glm::vec2 GetMousePosition();
        static CursorMode GetCursorMode();
        static void SetCursorMode(CursorMode mode);
    };
} // namespace VoxfabCore
