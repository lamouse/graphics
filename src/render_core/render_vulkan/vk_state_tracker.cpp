//
// Created by ziyu on 2026/12/3:星期四.
//

#include "vk_state_tracker.hpp"

#include "common/enum_util.hpp"
#include <meta>

#include "../pipeline_state.h"

namespace render {
struct DynamicPipelineState;
}

namespace render::vulkan {
namespace {
constexpr auto make_invalidation_flags() -> std::bitset<common::enum_count_v<Dirty>> {
    constexpr auto invalidation_flags = std::meta::reflect_constant_array(
        common::enum_to_array<Dirty>());
    std::bitset<common::enum_count_v<Dirty>> flags{};
    template for (constexpr Dirty flag : [:invalidation_flags:]) {
        flags[static_cast<uint8_t>(flag)] = true;
    }
    return flags;
}
}

StateTracker::StateTracker() {
    m_invalidation_flags = make_invalidation_flags();
}

void StateTracker::invalidateState() {
    m_dirty_flags = m_invalidation_flags;
}

void StateTracker::invalidateCommandBufferState() {
    m_dirty_flags = m_invalidation_flags;
}

void StateTracker::updateColorBlendingState(const DynamicPipelineState& state) {
    const bool old_state(m_state[DynamicPipelineStateFlags::ColorBlend]);
    const bool new_state(state[DynamicPipelineStateFlags::ColorBlend]);
    if (old_state != new_state) {
        m_state[DynamicPipelineStateFlags::ColorBlend] = new_state;
        exchange(Dirty::ColorBlend, true);
    }else {
        if (new_state && exchangeCheck(m_state.blendColor, state.blendColor)) {
            exchange(Dirty::ColorBlend, true);
        }
    }
}

void StateTracker::updateState(const DynamicPipelineState& state) {
    updateColorBlendingState(state);
    bool update_stencil_two_side = m_state[DynamicPipelineStateFlags::StencilTwoSide]
                                   != state[DynamicPipelineStateFlags::StencilTwoSide];
    const auto pipelineDynamicStaticUpdate = [this, &state](auto flag, auto dirtyFlag) {
        if (m_state[flag] != state[flag]) {
            m_state[flag] = state[flag];
            exchange(dirtyFlag, true);
        }
    };
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::StencilTest, Dirty::StencilTest);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::DepthClamp, Dirty::DepthClamp);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::DepthWrite, Dirty::DepthWrite);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::DepthBias, Dirty::DepthBias);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::DepthTest, Dirty::DepthTest);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::DepthBoundsTest, Dirty::DepthBoundsTest);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::RasterizerDiscard,
                                Dirty::RasterizerDiscard);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::PrimitiveRestart,
                                Dirty::PrimitiveRestart);
    pipelineDynamicStaticUpdate(DynamicPipelineStateFlags::StencilTwoSide, Dirty::StencilTwoSide);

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