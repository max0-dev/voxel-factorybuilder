#pragma once

#include <string>

// In VoxfabDev so it doesn't collide with core's global Log:: functions (core/src/Logging/CoreLog.h)
// when dev links core.
namespace VoxfabDev::Log {
    void Info(const char* msg);
    void Info(std::string msg);
    void Warn(const char* msg);
    void Warn(std::string msg);
    void Error(const char* msg);
    void Error(std::string msg);
} // namespace VoxfabDev::Log
