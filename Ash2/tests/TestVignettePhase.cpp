#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Config/VignetteConfig.hpp"
#include "Factory/VignetteFactory.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/VignettePhase.hpp"
#include "System/VignetteSystem.hpp"

namespace {

/// @brief 設定を ctx に載せ、見た目が none のビネットを生成する
void Setup(entt::registry& registry) {
  const VignetteLook look{
      .width = 1000.0,
      .height = 600.0,
      .blur = 100.0,
      .strength = 0.0,
      .swayAmplitude = 0.0,
      .swayPeriod = 1.0
  };
  VignetteConfig config;
  config.looks[U"none"] = look;
  config.looks[U"closed"] = look;
  registry.ctx().emplace<VignetteConfig>(std::move(config));
  VignetteFactory::Create(registry);
}

}  // namespace

TEST_CASE("VignettePhase - waits until the transition completes") {
  entt::registry registry;
  Setup(registry);
  VignettePhase phase{
      VignettePhase::Param{.lookName = U"closed", .duration = 1.0, .wait = true}
  };
  phase.onAfterPush(registry);

  auto first = phase.update(registry, FrameData{.dt = 0.5});
  REQUIRE(std::holds_alternative<PhaseCommand::None>(first.value()));

  VignetteSystem::Update(registry, 1.0);
  auto second = phase.update(registry, FrameData{.dt = 0.5});
  REQUIRE(std::holds_alternative<PhaseCommand::Pop>(second.value()));
}

TEST_CASE("VignettePhase - pops immediately when not waiting") {
  entt::registry registry;
  Setup(registry);
  VignettePhase phase{VignettePhase::Param{
      .lookName = U"closed", .duration = 1.0, .wait = false
  }};
  phase.onAfterPush(registry);

  auto cmd = phase.update(registry, FrameData{.dt = 0.0});
  REQUIRE(std::holds_alternative<PhaseCommand::Pop>(cmd.value()));
  REQUIRE(VignetteSystem::IsTransitioning(registry));
}

#endif
