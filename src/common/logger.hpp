#pragma once
#include <spdlog/spdlog.h>

#include <meta>
import common.utils;
namespace sys {
class LoggerSystem;
}

namespace common::logger {
enum class Module {
    Render,
    RenderVulkan,
};

void init();
auto getLogger() -> sys::LoggerSystem*;

}  // namespace common::logger

#define LOG_DEBUG(MODULE, FORMAT, ...) SPDLOG_DEBUG("[{}] " FORMAT, ::common::enum_to_string(MODULE).data() __VA_OPT__(, ) __VA_ARGS__)
#define LOG_INFO(MODULE, FORMAT, ...) SPDLOG_INFO("[{}] " FORMAT, ::common::enum_to_string(MODULE).data() __VA_OPT__(, ) __VA_ARGS__)
#define LOG_WARN(MODULE, FORMAT, ...) SPDLOG_WARN("[{}] " FORMAT, ::common::enum_to_string(MODULE).data() __VA_OPT__(, ) __VA_ARGS__)
#define LOG_ERROR(MODULE, FORMAT, ...) SPDLOG_ERROR("[{}] " FORMAT, ::common::enum_to_string(MODULE).data() __VA_OPT__(, ) __VA_ARGS__)
