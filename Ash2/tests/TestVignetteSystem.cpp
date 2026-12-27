#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/DrawColor.hpp"
#include "Component/Drawable.hpp"
#include "Config/VignetteConfig.hpp"
#include "Factory/VignetteFactory.hpp"
#include "System/VignetteSystem.hpp"

namespace {

/// @brief 揺れのない見た目を作る
[[nodiscard]] VignetteLook MakeLook(double height, double strength) {
  return VignetteLook{
      .width = 1000.0,
      .height = height,
      .blur = 100.0,
      .strength = strength,
      .swayAmplitude = 0.0,
      .swayPeriod = 4.0
  };
}

/// @brief 設定を ctx に載せ、見た目が none のビネットを生成する
[[nodiscard]] entt::entity Setup(entt::registry& registry) {
  VignetteConfig config;
  config.looks[U"none"] = MakeLook(600.0, 0.0);
  config.looks[U"closed"] = MakeLook(0.0, 1.0);
  VignetteLook swaying = MakeLook(600.0, 0.5);
  swaying.swayAmplitude = 10.0;
  config.looks[U"swaying"] = swaying;
  registry.ctx().emplace<VignetteConfig>(std::move(config));
  return VignetteFactory::Create(registry);
}

/// @brief 描画データに反映された楕円の大きさ
[[nodiscard]] SizeF SizeOf(const entt::registry& registry, entt::entity e) {
  return std::get<VignetteDrawable>(registry.get<Drawable>(e)).size;
}

/// @brief 描画色に反映された濃さ
[[nodiscard]] double StrengthOf(
    const entt::registry& registry, entt::entity e
) {
  return registry.get<DrawColor>(e).color.a;
}

}  // namespace

TEST_CASE("VignetteSystem - transition progresses and completes") {
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"closed", 1.0);

  VignetteSystem::Update(registry, 0.5);
  REQUIRE(VignetteSystem::IsTransitioning(registry));
  REQUIRE(SizeOf(registry, entity).y == Approx(300.0));

  VignetteSystem::Update(registry, 0.6);
  REQUIRE_FALSE(VignetteSystem::IsTransitioning(registry));
  REQUIRE(SizeOf(registry, entity).y == Approx(0.0));
  REQUIRE(StrengthOf(registry, entity) == Approx(1.0));
}

TEST_CASE("VignetteSystem - strength rises in the first half") {
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"closed", 1.0);

  VignetteSystem::Update(registry, 0.25);
  REQUIRE(StrengthOf(registry, entity) == Approx(0.5));
  VignetteSystem::Update(registry, 0.25);
  REQUIRE(StrengthOf(registry, entity) == Approx(1.0));
}

TEST_CASE("VignetteSystem - strength falls in the second half") {
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"closed", 0.0);
  VignetteSystem::StartTransition(registry, U"none", 1.0);

  VignetteSystem::Update(registry, 0.5);
  REQUIRE(StrengthOf(registry, entity) == Approx(1.0));
  VignetteSystem::Update(registry, 0.25);
  REQUIRE(StrengthOf(registry, entity) == Approx(0.5));
}

TEST_CASE("VignetteSystem - new transition starts from the current look") {
  // 変化の途中で次の指定が来たら、その時点の見た目から変える
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"closed", 1.0);
  VignetteSystem::Update(registry, 0.25);
  const double height = SizeOf(registry, entity).y;

  VignetteSystem::StartTransition(registry, U"none", 1.0);
  VignetteSystem::Update(registry, 0.0);
  REQUIRE(SizeOf(registry, entity).y == Approx(height));
  REQUIRE(StrengthOf(registry, entity) == Approx(0.5));
}

TEST_CASE("VignetteSystem - zero duration switches immediately") {
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"closed", 0.0);
  REQUIRE_FALSE(VignetteSystem::IsTransitioning(registry));

  VignetteSystem::Update(registry, 0.0);
  REQUIRE(StrengthOf(registry, entity) == Approx(1.0));
}

TEST_CASE("VignetteSystem - size sways over the period") {
  entt::registry registry;
  const auto entity = Setup(registry);
  VignetteSystem::StartTransition(registry, U"swaying", 0.0);

  // 周期 4 秒の 1/4 で最も広がり、3/4 で最も縮む
  VignetteSystem::Update(registry, 1.0);
  REQUIRE(SizeOf(registry, entity).x == Approx(1010.0));
  REQUIRE(SizeOf(registry, entity).y == Approx(610.0));

  VignetteSystem::Update(registry, 2.0);
  REQUIRE(SizeOf(registry, entity).x == Approx(990.0));
  REQUIRE(SizeOf(registry, entity).y == Approx(590.0));
}

TEST_CASE("VignetteSystem::StartTransition - unknown name throws") {
  entt::registry registry;
  static_cast<void>(Setup(registry));
  REQUIRE_THROWS_AS(
      VignetteSystem::StartTransition(registry, U"unknown", 1.0), Error
  );
}

#endif
