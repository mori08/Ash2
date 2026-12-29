#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Bubble.hpp"
#include "Component/Diver.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/DiverSystem.hpp"

namespace {

const RectF kArea{0.0, 360.0, 1280.0, 360.0};
const BubbleConfig kBubble{
    .color = ColorF{0.1},
    .interval = 1.0,
    .intervalJitter = 0.5,
    .popMargin = 5.0,
    .farScale = 0.35,
    .popAlpha = 0.45,
    .rise = 100.0,
    .speed = 20.0,
    .radius = 5.0,
};
const DiveConfig kDive{
    .x = 955.0,
    .entryY = 500.0,
    .fallSpeed = 240.0,
    .sinkSpeed = 80.0,
    .slowdownTime = 0.3,
    .splashCount = 20,
    .trailInterval = 0.1,
    .bodyHalfWidth = 30.0,
    .bodyHeight = 28.0,
    .rise = {.min = 60.0, .max = 180.0},
    .speed = {.min = 100.0, .max = 220.0},
    .radius = {.min = 7.0, .max = 15.0},
};

entt::entity MakeDiver(entt::registry& registry, double y) {
  const auto entity = registry.create();
  registry.emplace<Diver>(entity, Diver{.speed = kDive.fallSpeed});
  registry.emplace<DrawPos>(entity, DrawPos{.pos = Vec2{kDive.x, y}});
  return entity;
}

void Advance(entt::registry& registry, double dt) {
  DiverSystem::Update(registry, FrameData{.dt = dt}, kDive, kBubble, kArea);
}

/// @brief 水に入った直後の主人公を作る
entt::entity MakeSubmergedDiver(entt::registry& registry) {
  const auto diver = MakeDiver(registry, kDive.entryY);
  Advance(registry, 0.0);
  return diver;
}

}  // namespace

TEST_CASE("DiverSystem::Update - falls at the fall speed above the water") {
  entt::registry registry;
  // 沼の奥の端を越えても、水に入る位置までは落ち続ける
  const auto diver = MakeDiver(registry, 300.0);

  Advance(registry, 0.5);

  REQUIRE(registry.get<DrawPos>(diver).pos.y == Approx(420.0));
  REQUIRE_FALSE(registry.all_of<Submerged>(diver));
  REQUIRE(registry.view<Bubble>().empty());
}

TEST_CASE("DiverSystem::Update - splashes visible bubbles on entering water") {
  entt::registry registry;
  const auto diver = MakeDiver(registry, kDive.entryY - 1.0);

  Advance(registry, 0.1);

  REQUIRE(registry.all_of<Submerged>(diver));
  REQUIRE(
      registry.view<Bubble>().size() == static_cast<size_t>(kDive.splashCount)
  );
  for (const auto [entity, bubble, drawColor] :
       registry.view<const Bubble, const DrawColor>().each()) {
    REQUIRE(bubble.popY >= kArea.y + kBubble.popMargin);
    REQUIRE(bubble.popY <= kArea.y + kArea.h);
    REQUIRE(drawColor.color.a == Approx(kBubble.popAlpha));
  }
}

TEST_CASE("DiverSystem::Update - slows down to the sink speed in water") {
  entt::registry registry;
  const auto diver = MakeSubmergedDiver(registry);

  Advance(registry, 0.1);
  REQUIRE(registry.get<Diver>(diver).speed < kDive.fallSpeed);
  REQUIRE(registry.get<Diver>(diver).speed > kDive.sinkSpeed);

  Advance(registry, 10.0);
  REQUIRE(registry.get<Diver>(diver).speed == Approx(kDive.sinkSpeed));
}

TEST_CASE("DiverSystem::Update - sinking does not depend on the frame rate") {
  entt::registry coarse;
  const auto coarseDiver = MakeSubmergedDiver(coarse);
  entt::registry fine;
  const auto fineDiver = MakeSubmergedDiver(fine);

  Advance(coarse, 1.0);
  for (int32 i = 0; i < 100; ++i) {
    Advance(fine, 0.01);
  }

  REQUIRE(
      coarse.get<DrawPos>(coarseDiver).pos.y ==
      Approx(fine.get<DrawPos>(fineDiver).pos.y)
  );
}

TEST_CASE("DiverSystem::Update - keeps emitting bubbles while sinking") {
  entt::registry registry;
  (void)MakeSubmergedDiver(registry);
  const size_t splashed = registry.view<Bubble>().size();

  // 間隔の 3.5 倍で3つ出る
  Advance(registry, kDive.trailInterval * 3.5);

  REQUIRE(registry.view<Bubble>().size() == splashed + 3);
}

#endif
