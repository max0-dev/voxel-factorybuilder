#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>

namespace VoxfabCore {
    struct WindowContext {
        std::string title = "Window";
        int width = 1600;
        int height = 800;
    };

    class Window {
      private:
        GLFWwindow* mPtr;
        WindowContext mContext;

      public:
        explicit Window(WindowContext context);
        Window();
        Window(const Window&) = default;
        Window(Window&&) = delete;
        Window& operator=(const Window&) = default;
        Window& operator=(Window&&) = delete;
        ~Window();

        bool ShouldClose() const;
        GLFWwindow* GetNative() const { return mPtr; }
        void SwapBuffers();
        void SetVSync(bool enabled) { glfwSwapInterval(enabled ? 1 : 0); }
        int GetWidth() const { return mContext.width; }
        int GetHeight() const { return mContext.height; }
    };
}; // namespace VoxfabCore
