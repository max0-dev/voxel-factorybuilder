#pragma once
#include <memory>

namespace VoxfabCore {
    template<typename T>
    using HardRef = std::shared_ptr<T>;
}