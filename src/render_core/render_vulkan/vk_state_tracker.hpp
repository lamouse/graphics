#pragma once

#ifndef GRAPHICS_VK_STATE_TRACKER_HPP
#define GRAPHICS_VK_STATE_TRACKER_HPP

#include "common/enum_util.hpp"
#include "render_core/pipeline_state.h"

#include <bitset>

namespace render::vulkan {
namespace Dirty {
enum Flags : uint8_t {
    ColorBlendEnable = 0,
    ColorBlending,
    StencilTest,
    DepthClamp,
    DepthWrite,
    DepthBiasEnable,
    DepthBias,
    DepthTest,
    DepthBoundsTestEnable,
    DepthBoundsTest,
    RasterizerDiscard,
    PrimitiveRestart,
    StencilTwoSide,
    CullMode,
    StencilProperties,
    StencilOp,
    DepthComparison,
    ViewPort,
    Scissor,
};
}

class StateTracker {
    public:
        StateTracker();
        void invalidateState();
        void invalidateCommandBufferState();

        [[nodiscard]] auto getPipelineDynamicState() const -> DynamicPipelineState const& {
            return m_state;
        }

        void updateState(const DynamicPipelineState& state);
        auto touchColorBlendEnable() -> bool { return exchange(Dirty::ColorBlendEnable, false); }
        auto touchColorBlending() -> bool { return exchange(Dirty::ColorBlending, false); }
        auto touchCullMode() -> bool { return exchange(Dirty::CullMode, false); }
        auto touchStencilTest() -> bool { return exchange(Dirty::StencilTest, false); }
        auto touchDepthClamp() -> bool { return exchange(Dirty::DepthClamp, false); }
        auto touchDepthWrite() -> bool { return exchange(Dirty::DepthWrite, false); }
        auto touchDepthBiasEnable() -> bool { return exchange(Dirty::DepthBiasEnable, false); }
        auto touchDepthBias() -> bool { return exchange(Dirty::DepthBias, false); }
        auto touchDepthTest() -> bool { return exchange(Dirty::DepthTest, false); }

        auto touchDepthBoundsTestEnable() -> bool {
            return exchange(Dirty::DepthBoundsTestEnable, false);
        }

        auto touchDepthBoundsTest() -> bool {
            return exchange(Dirty::DepthBoundsTest, false);
        }

        auto touchRasterizerDiscard() -> bool { return exchange(Dirty::RasterizerDiscard, false); }
        auto touchPrimitiveRestart() -> bool { return exchange(Dirty::PrimitiveRestart, false); }
        auto touchStencilTwoSide() -> bool { return exchange(Dirty::StencilTwoSide, false); }
        auto touchStencilProperties() -> bool { return exchange(Dirty::StencilProperties, false); }
        auto touchStencilOp() -> bool { return exchange(Dirty::StencilOp, false); }
        auto touchDepthComparison() -> bool { return exchange(Dirty::DepthComparison, false); }
        auto touchViewPort() -> bool { return exchange(Dirty::ViewPort, false); }
        auto touchScissor() -> bool { return exchange(Dirty::Scissor, false); }

        template <typename T>
        static auto exchangeCheck(T& old_value, T new_value) -> bool {
            const bool result = old_value != new_value;
            if (result) {
                old_value = new_value;
            }
            return result;
        }

    private:
        bool exchange(Dirty::Flags id, bool new_value) {
            const bool is_dirty = m_dirty_flags[id];
            m_dirty_flags[id] = new_value;
            return is_dirty;
        }

        DynamicPipelineState m_state;
        std::bitset<common::enum_count_v<Dirty::Flags>> m_dirty_flags;
        std::bitset<common::enum_count_v<Dirty::Flags>> m_invalidation_flags;
};
}

#endif //GRAPHICS_VK_STATE_TRACKER_HPP