#include "Phase/PhaseWithStack.hpp"

void PhaseWithStack::onAfterPush(entt::registry& registry) {
  onAfterPushSelf(registry);
  m_inner.emplace(makeFirstPhase(), registry);
}

PhaseCommand PhaseWithStack::update(
    entt::registry& registry, const FrameData& frameData
) {
  if (!m_inner) throw Error{U"積まれていない PhaseWithStack が更新された"};
  auto& inner = *m_inner;
  updateSelf(registry, frameData);
  inner.update(registry, frameData);

  // 内側の Exit と Reset は内側のスタックにしか効かないため、外へはここで伝える
  if (inner.isExitRequested()) return PhaseCommand::Exit{};
  if (inner.isEmpty()) return PhaseCommand::Pop{};
  return PhaseCommand::None{};
}

void PhaseWithStack::onBeforePop(entt::registry& registry) {
  if (!m_inner) throw Error{U"積まれていない PhaseWithStack が取り出された"};
  auto& inner = *m_inner;
  inner.clear(registry);
  m_inner.reset();
  onBeforePopSelf(registry);
}
