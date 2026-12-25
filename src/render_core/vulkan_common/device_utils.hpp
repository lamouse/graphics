#pragma once

#include <vulkan/vulkan.hpp>
#include <unordered_map>
#include <set>
// Define all features which may be used by the implementation here.
// Vulkan version in the macro describes the minimum version required for feature availability.
// If the Vulkan version is lower than the required version, the named extension is required.

#define FOR_EACH_VK_FEATURE_1_2(FEATURE)                             \
    FEATURE(KHR, TimelineSemaphore, TIMELINE_SEMAPHORE, timeline_semaphore)

#define FOR_EACH_VK_FEATURE_1_3(FEATURE)                                             \
    FEATURE(KHR, DynamicRendering, DYNAMIC_RENDERING, dynamic_rendering)

// Define all features which may be used by the implementation and require an extension here.
#define FOR_EACH_VK_FEATURE_EXT(FEATURE)                                                          \
    FEATURE(EXT, ExtendedDynamicState, EXTENDED_DYNAMIC_STATE, extended_dynamic_state)            \
    FEATURE(EXT, ExtendedDynamicState2, EXTENDED_DYNAMIC_STATE_2, extended_dynamic_state2)        \
    FEATURE(EXT, ExtendedDynamicState3, EXTENDED_DYNAMIC_STATE_3, extended_dynamic_state3)        \
    FEATURE(EXT, LineRasterization, LINE_RASTERIZATION, line_rasterization)                       \
    FEATURE(EXT, PrimitiveTopologyListRestart, PRIMITIVE_TOPOLOGY_LIST_RESTART,                   \
            primitive_topology_list_restart)                                                      \
    FEATURE(EXT, Robustness2, ROBUSTNESS_2, robustness2)                                          \
    FEATURE(EXT, VertexInputDynamicState, VERTEX_INPUT_DYNAMIC_STATE, vertex_input_dynamic_state) 

// Define miscellaneous extensions which may be used by the implementation here.
#define FOR_EACH_VK_EXTENSION(EXTENSION)                                       \
    EXTENSION(EXT, CONSERVATIVE_RASTERIZATION, conservative_rasterization)     \
    EXTENSION(EXT, TOOLING_INFO, tooling_info)                                 \
    EXTENSION(KHR, PUSH_DESCRIPTOR, push_descriptor)                           \
    EXTENSION(KHR, SWAPCHAIN, swapchain)                                       \
    EXTENSION(KHR, SWAPCHAIN_MUTABLE_FORMAT, swapchain_mutable_format)         
          

// Define extensions where the absence of the extension may result in a degraded experience.
#define FOR_EACH_VK_RECOMMENDED_EXTENSION(EXTENSION_NAME)            \
    EXTENSION_NAME(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) \
    EXTENSION_NAME(VK_EXT_DEPTH_BIAS_CONTROL_EXTENSION_NAME)         \
    EXTENSION_NAME(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME)     \
    EXTENSION_NAME(VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME)   \
    EXTENSION_NAME(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME)   \
    EXTENSION_NAME(VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME)       \
    EXTENSION_NAME(VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME)         \
    EXTENSION_NAME(VK_EXT_VERTEX_INPUT_DYNAMIC_STATE_EXTENSION_NAME)


namespace render::vulkan::utils {
auto GetFormatProperties(vk::PhysicalDevice physical)
    -> std::unordered_map<vk::Format, vk::FormatProperties>;
enum class NvidiaArchitecture {
    Arch_KeplerOrOlder,
    Arch_Maxwell,
    Arch_Pascal,
    Arch_Volta,
    Arch_Turing,
    Arch_AmpereOrNewer
};
// Misc features
struct MiscFeatures {
        bool is_optimal_astc_supported{};           ///< Support for all guest ASTC formats.
        bool is_blit_depth24_stencil8_supported{};  ///< Support for blitting from and to D24S8.
        bool is_blit_depth32_stencil8_supported{};  ///< Support for blitting from and to D32S8.
        bool is_warp_potentially_bigger{};          ///< Host warp size can be bigger than guest.
        bool is_integrated{};                       ///< Is GPU an iGPU.
        bool is_virtual{};                          ///< Is GPU a virtual GPU.
        bool is_non_gpu{};                     ///< Is SoftwareRasterizer, FPGA, non-GPU device.
        bool has_broken_compute{};             ///< Compute shaders can cause crashes
        bool has_broken_cube_compatibility{};  ///< Has broken cube compatibility bit
        bool has_broken_parallel_compiling{};  ///< Has broken parallel shader compiling.
        bool has_renderdoc{};                  ///< Has RenderDoc attached
        bool has_nsight_graphics{};            ///< Has Nsight Graphics attached
        bool has_radeon_gpu_profiler{};        ///< Has Radeon GPU Profiler attached.
        bool must_emulate_scaled_formats{};    ///< Requires scaled vertex format emulation
        bool dynamic_state3_blending{};        ///< Has all blending features of dynamic_state3.
        bool dynamic_state3_enables{};         ///< Has all enables features of dynamic_state3.
        bool supports_conditional_barriers{};  ///< Allows barriers in conditional control flow.
};
/// Format usage descriptor.
auto getNvidiaArchitecture(vk::PhysicalDevice physical,
                           const std::set<std::string, std::less<>>& exts) -> NvidiaArchitecture;

[[nodiscard]] auto checkBrokenCompute(vk::DriverId driver_id, uint32_t driver_version) -> bool;

auto extensionListForVulkan(const std::set<std::string, std::less<>>& extensions)
    -> std::vector<const char*>;

}  // namespace render::vulkan::utils