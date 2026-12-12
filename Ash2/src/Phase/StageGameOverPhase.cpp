#include "Phase/StageGameOverPhase.hpp"

#include "Frame/FrameData.hpp"
#include "Phase/TestMenuPhase.hpp"
#include "System/BattleSystem.hpp"

namespace {
/// 結果を表示してから TestMenuPhase へ戻るまでの秒数
constexpr double kDisplaySec = 3.0;
}  // namespace

void StageGameOverPhase::onAfterPush(entt::registry& /*registry*/) {
  m_elapsed = 0.0;
}

PhaseCommand StageGameOverPhase::update(
    entt::registry& registry, const FrameData& frameData
) {
  BattleSystem::UpdateAftermath(registry, frameData);

  m_elapsed += frameData.dt;
  if (m_elapsed >= kDisplaySec) {
    // TODO(#348): 遷移先を TestMenuPhase に決め打ちしている
    return PhaseCommand::Reset{.nextPhase = std::make_unique<TestMenuPhase>()};
  }
  return PhaseCommand::None{};
}
