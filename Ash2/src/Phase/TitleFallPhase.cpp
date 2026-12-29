#include "Phase/TitleFallPhase.hpp"

#include "Component/Diver.hpp"
#include "Config/TitleConfig.hpp"
#include "Factory/DiverFactory.hpp"

void TitleFallPhase::onAfterPush(entt::registry& registry) {
  m_diver =
      DiverFactory::Create(registry, registry.ctx().get<TitleConfig>().dive);
}

PhaseCommand TitleFallPhase::update(
    entt::registry& registry, const FrameData& /*frameData*/
) {
  if (!registry.all_of<Submerged>(m_diver)) return PhaseCommand::None{};
  return PhaseCommand::Pop{};
}
