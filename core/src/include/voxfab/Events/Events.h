#pragma once
#include "voxfab/Events/Event.h"

namespace Events {
    class WindowResized : public VoxfabCore::Event {
      private:
        int mWidth;
        int mHeight;

      public:
        WindowResized(int width, int height) : mWidth(width), mHeight(height) {}
        [[nodiscard]] int width() const { return mWidth; }
        [[nodiscard]] int height() const { return mHeight; }
    };
} // namespace Events
