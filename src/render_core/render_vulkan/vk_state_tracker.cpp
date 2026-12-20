//
// Created by ziyu on 2026/12/3:星期四.
//

#include "vk_state_tracker.hpp"

#include "common/enum_util.hpp"
#include <meta>
#include <iostream>

#include "../pipeline_state.h"

namespace render {
struct DynamicPipelineState;
}

namespace render::vulkan {
namespace {
constexpr auto make_invalidation_flags() -> std::bitset<common::enum_count_v<Dirty::Flags>> {
    constexpr auto invalidation_flags = std::meta::reflect_constant_array(
        common::enum_to_array<Dirty::Flags>());
    std::bitset<common::enum_count_v<Dirty::Flags>> flags{};
    template for (constexpr Dirty::Flags flag : [:invalidation_flags:]) {
        flags[flag] = true;
    }
    return flags;
}
}

StateTracker::StateTracker() {
    m_invalidation_flags = make_invalidation_flags();
    m_dirty_flags = m_invalidation_flags;
}

void StateTracker::invalidateState() {
    m_dirty_flags = m_invalidation_flags;
}

void StateTracker::invalidateCommandBufferState() {
    m_dirty_flags = m_invalidation_flags;
}

void StateTracker::updateState(const DynamicPipelineState& state) {
    const bool update_stencil_two_side = m_state[PipelineState::StencilTwoSide]
                                         != state[PipelineState::StencilTwoSide];
    const auto pipelineDynamicStaticUpdate = [this, &state](auto flag, auto dirtyFlag) {
        if (m_state[flag] != state[flag]) {
            m_state[flag] = state[flag];
            exchange(dirtyFlag, true);
        }
    };
    pipelineDynamicStaticUpdate(PipelineState::ColorBlend, Dirty::ColorBlendEnable);
    pipelineDynamicStaticUpdate(PipelineState::StencilTest, Dirty::StencilTest);
    pipelineDynamicStaticUpdate(PipelineState::DepthClamp, Dirty::DepthClamp);
    pipelineDynamicStaticUpdate(PipelineState::DepthWrite, Dirty::DepthWrite);
    pipelineDynamicStaticUpdate(PipelineState::DepthBias, Dirty::DepthBiasEnable);
    pipelineDynamicStaticUpdate(PipelineState::DepthTest, Dirty::DepthTest);
    pipelineDynamicStaticUpdate(PipelineState::DepthBoundsTest,
                                Dirty::DepthBoundsTestEnable);
    pipelineDynamicStaticUpdate(PipelineState::RasterizerDiscard,
                                Dirty::RasterizerDiscard);
    pipelineDynamicStaticUpdate(PipelineState::PrimitiveRestart,
                                Dirty::PrimitiveRestart);
    pipelineDynamicStaticUpdate(PipelineState::StencilTwoSide, Dirty::StencilTwoSide);

    if (exchangeCheck(m_state.blendColor, state.blendColor)) {
        exchange(Dirty::ColorBlending, true);
    }

    if (exchangeCheck(m_state.stencilFrontProperties, state.stencilFrontProperties)
        || update_stencil_two_side) {
        exchange(Dirty::StencilProperties, true);
    }
    if (exchangeCheck(m_state.stencilBackProperties, state.stencilBackProperties)
        || update_stencil_two_side) {
        exchange(Dirty::StencilProperties, true);
    }
    if (exchangeCheck(m_state.depthComparison, state.depthComparison)) {
        exchange(Dirty::DepthComparison, true);
    }
    if (exchangeCheck(m_state.cullMode, state.cullMode)) {
        exchange(Dirty::CullMode, true);
    }
    if (exchangeCheck(m_state.frontStencilOp, state.frontStencilOp) || update_stencil_two_side) {
        exchange(Dirty::StencilOp, true);
    }
    if (exchangeCheck(m_state.backStencilOp, state.backStencilOp) || update_stencil_two_side) {
        exchange(Dirty::StencilOp, true);
    }
    if (exchangeCheck(m_state.viewport, state.viewport)) {
        exchange(Dirty::ViewPort, true);
    }

    if (exchangeCheck(m_state.scissors, state.scissors)) {
        exchange(Dirty::Scissor, true);
    }
}
}
