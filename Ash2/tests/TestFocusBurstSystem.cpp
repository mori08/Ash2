#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Bubble.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/FocusBurstSystem.hpp"

namespace {

const RectF kArea{0.0, 100.0, 800.0, 500.0};
const BubbleConfig kBubbleConfig{
    .color = ColorF{0.1, 0.2, 0.3},
    .interval = 1.0,
    .intervalJitter = 0.5,
    .popMargin = 5.0,
    .farScale = 0.35,
    .popAlpha = 0.8,
    .rise = 100.0,
    .speed = 20.0,
    .radius = 5.0,
};
const FocusBurstConfig kConfig{
    .count = 50,
    .cooldown = 0.5,
    .offsetX = {.min = 70.0, .max = 120.0},
    .popOffsetYMin = -8.0,
    .popOffsetYMax = 16.0,
    .rise = {.min = 15.0, .max = 60.0},
    .speed = {.min = 35.0, .max = 75.0},
    .radius = {.min = 2.5, .max = 5.5},
};
constexpr Vec2 kButtonPos{400.0, 450.0};

entt::entity MakeButton(entt::registry& registry) {
  const auto button = registry.create();
  registry.emplace<DrawPos>(button, DrawPos{.pos = kButtonPos});
  return button;
}

}  // namespace

TEST_CASE(
    "FocusBurstSystem::Spawn - spawns count bubbles for a focus entered"
) {
  entt::registry registry;
  const auto button = MakeButton(registry);

  FocusBurstSystem::Spawn(
      registry, FrameData{}, button, kConfig, kBubbleConfig, kArea
  );

  REQUIRE(registry.view<Bubble>().size() == 50);
}

TEST_CASE("FocusBurstSystem::Spawn - spawns nothing without a focus entered") {
  entt::registry registry;
  (void)MakeButton(registry);

  FocusBurstSystem::Spawn(
      registry, FrameData{}, none, kConfig, kBubbleConfig, kArea
  );

  REQUIRE(registry.view<Bubble>().empty());
}

TEST_CASE("FocusBurstSystem::Spawn - bubbles pop around the button") {
  entt::registry registry;
  const auto button = MakeButton(registry);

  FocusBurstSystem::Spawn(
      registry, FrameData{}, button, kConfig, kBubbleConfig, kArea
  );

  for (const auto [entity, bubble, drawPos] :
       registry.view<const Bubble, const DrawPos>().each()) {
    // 左右どちらかへ、範囲の分だけ離れる
    const double distance = Abs(drawPos.pos.x - kButtonPos.x);
    REQUIRE(distance >= 70.0 - 1.0e-9);
    REQUIRE(distance <= 120.0 + 1.0e-9);
    REQUIRE(bubble.popY >= kButtonPos.y - 8.0);
    REQUIRE(bubble.popY <= kButtonPos.y + 16.0);
  }
}

TEST_CASE("FocusBurstSystem::Spawn - rise, speed and radius stay in range") {
  entt::registry registry;
  const auto button = MakeButton(registry);

  FocusBurstSystem::Spawn(
      registry, FrameData{}, button, kConfig, kBubbleConfig, kArea
  );

  for (const auto [entity, bubble, drawPos, drawable] :
       registry.view<const Bubble, const DrawPos, const Drawable>().each()) {
    // 奥行きの倍率は水面で farScale、下端で 1
    const double scale = 0.35 + 0.65 * bubble.depthRate;
    const double rise = (drawPos.pos.y - bubble.popY) / scale;
    const double radius = std::get<CircleDrawable>(drawable).radius / scale;
    REQUIRE(rise >= 15.0 - 1.0e-9);
    REQUIRE(rise <= 60.0 + 1.0e-9);
    REQUIRE(bubble.speed / scale >= 35.0 - 1.0e-9);
    REQUIRE(bubble.speed / scale <= 75.0 + 1.0e-9);
    REQUIRE(radius >= 2.5 - 1.0e-9);
    REQUIRE(radius <= 5.5 + 1.0e-9);
  }
}

#endif
