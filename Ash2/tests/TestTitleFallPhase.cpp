#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Diver.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/SpriteAnimation.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/TitleFallPhase.hpp"
#include "tests/Support/TitleTestSetup.hpp"

TEST_CASE("TitleFallPhase::onAfterPush - creates a fallen diver above screen") {
  entt::registry registry;
  TitleTest::SetupContext(registry);
  TitleFallPhase phase;

  phase.onAfterPush(registry);

  REQUIRE(registry.view<Diver>().size() == 1);
  const auto diver = registry.view<Diver>().front();
  REQUIRE(registry.get<DrawPos>(diver).pos.y <= 0.0);
  REQUIRE(registry.get<SpriteAnimation>(diver).currentClip == U"downed");
  REQUIRE(registry.get<DrawColor>(diver).color == ColorF{0.0});
}

TEST_CASE("TitleFallPhase::update - pops once the diver is in the water") {
  entt::registry registry;
  TitleTest::SetupContext(registry);
  TitleFallPhase phase;
  phase.onAfterPush(registry);

  const auto before = phase.update(registry, FrameData{});
  REQUIRE(std::holds_alternative<PhaseCommand::None>(before.value()));

  registry.emplace<Submerged>(
      registry.view<Diver>().front(), Submerged{.bubbleWait = 1.0}
  );
  const auto after = phase.update(registry, FrameData{});
  REQUIRE(std::holds_alternative<PhaseCommand::Pop>(after.value()));
}

#endif
