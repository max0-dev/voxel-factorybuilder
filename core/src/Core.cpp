#include "voxfab/Core.h"

#include <fmt/base.h>

namespace VoxfabCore {

void PrintGreeting(std::string_view from) {
    fmt::println("Hello from {}", from);
}

} // namespace VoxfabCore
