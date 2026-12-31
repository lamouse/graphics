#include "vk_debug_callback.hpp"
#include "common/logger.hpp"
#include <spdlog/spdlog.h>
namespace render::vulkan {
namespace {
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;

VKAPI_ATTR auto VKAPI_CALL
debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              vk::DebugUtilsMessageTypeFlagsEXT /*messageType*/,
              const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void* /*pUserData*/)
    -> vk::Bool32 {
    switch (messageSeverity) {
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning: {
            LOG_WARN(LOG_MODULE ,"validation layer: {}", pCallbackData->pMessage);
            break;
        }
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo: {
            LOG_DEBUG(LOG_MODULE ,"validation layer: {}", pCallbackData->pMessage);
            break;
        }
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError: {
            LOG_ERROR(LOG_MODULE ,"validation layer: {}", pCallbackData->pMessage);
            break;
        }
        default:
            LOG_ERROR(LOG_MODULE, "validation layer unknow messageSeverity: {}", pCallbackData->pMessage);
    }

    return vk::False;
}

}  // namespace
auto createDebugMessenger(::vk::Instance instance) -> DebugUtilsMessenger {
    ::vk::DebugUtilsMessengerCreateInfoEXT createInfo =
        ::vk::DebugUtilsMessengerCreateInfoEXT()
            .setMessageSeverity(vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eError)
            .setMessageType(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                            vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance);
    createInfo.pfnUserCallback = debugCallback;
    return DebugUtilsMessenger{instance.createDebugUtilsMessengerEXT(createInfo, nullptr),
                               instance};
}
}  // namespace render::vulkan