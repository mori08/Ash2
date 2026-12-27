#include "Phase/VignettePhase.hpp"

#include "System/VignetteSystem.hpp"

VignettePhase::VignettePhase(Param param) : m_param(std::move(param)) {}

void VignettePhase::onAfterPush(entt::registry& registry) {
  VignetteSystem::StartTransition(registry, m_param.lookName, m_param.duration);
}

PhaseCommand VignettePhase::update(entt::registry& registry, const FrameData&) {
  if (m_param.wait && VignetteSystem::IsTransitioning(registry)) {
    return PhaseCommand::None{};
  }
  return PhaseCommand::Pop{};
}
