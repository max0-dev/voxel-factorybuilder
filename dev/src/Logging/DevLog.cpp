#include "Logging/DevLog.h"
#include "voxfab/Logger.h"
#include <format>
#include <spdlog/spdlog.h>
#include <string>
using namespace VoxfabCore;

void Log::Info(const char* msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Info, .src = LogSource::Editor}
    );
    spdlog::info(std::format("[DEV] -> {}", msg));
#endif
}
void Log::Info(std::string msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Info, .src = LogSource::Editor}
    );
    spdlog::info(std::format("[DEV] -> {}", msg));
#endif
}

void Log::Warn(const char* msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Warning, .src = LogSource::Editor}
    );
    spdlog::warn(std::format("[DEV] -> {}", msg));
#endif
}

void Log::Warn(std::string msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Warning, .src = LogSource::Editor}
    );
    spdlog::warn(std::format("[DEV] -> {}", msg));
#endif
}

void Log::Error(const char* msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Error, .src = LogSource::Editor}
    );
    spdlog::error(std::format("[DEV] -> {}", msg));
#endif
}
void Log::Error(std::string msg) {
#ifdef VOXFAB_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Error, .src = LogSource::Editor}
    );
    spdlog::error(std::format("[DEV] -> {}", msg));
#endif
}
