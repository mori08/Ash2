#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/FocusUnderline.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"
#include "Config/TitleConfig.hpp"
#include "System/FocusUnderlineSystem.hpp"
#include "System/HierarchySystem.hpp"

namespace {

const ColorF kColor{0.1, 0.2, 0.3};
const FocusUnderlineConfig kConfig{
    .offsetY = 20.0,
    .halfWidth = 70.0,
    .thickness = 2.0,
    .growDuration = 0.5,
    .color = kColor,
};
constexpr Vec2 kButtonPos{300.0, 400.0};

/// @brief 選択中のボタンを作る
entt::entity MakeFocusedButton(
    entt::registry& registry, Vec2 pos = kButtonPos
) {
  const auto button = registry.create();
  registry.emplace<DrawPos>(
      button, DrawPos{.pos = pos, .layer = DrawLayer::kHud}
  );
  registry.emplace<Focused>(button);
  return button;
}

/// @brief 下線を1つ返す。ちょうど1つでなければ失敗する
entt::entity OnlyUnderline(const entt::registry& registry) {
  const auto view = registry.view<FocusUnderline>();
  REQUIRE(view.size() == 1);
  return view.front();
}

double HalfWidthOf(const entt::registry& registry, entt::entity underline) {
  return std::get<QuadDrawable>(registry.get<Drawable>(underline))
      .vertices[2]
      .x;
}

}  // namespace

TEST_CASE(
    "FocusUnderlineSystem::Update - creates an underline under the button"
) {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto button = MakeFocusedButton(registry);

  FocusUnderlineSystem::Update(registry, 0.0, button, kConfig);

  const auto underline = OnlyUnderline(registry);
  const auto& drawPos = registry.get<DrawPos>(underline);
  REQUIRE(drawPos.pos == kButtonPos + Vec2{0.0, 20.0});
  REQUIRE(drawPos.layer == DrawLayer::kHud);
  REQUIRE(registry.get<DrawColor>(underline).color == kColor);
  REQUIRE(registry.get<Hierarchy>(underline).parent() == button);
}

TEST_CASE(
    "FocusUnderlineSystem::Update - starts with zero width and full thickness"
) {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto button = MakeFocusedButton(registry);

  FocusUnderlineSystem::Update(registry, 0.0, button, kConfig);

  const auto underline = OnlyUnderline(registry);
  const auto& quad = std::get<QuadDrawable>(registry.get<Drawable>(underline));
  REQUIRE(quad.vertices[0] == Vec2{0.0, 0.0});
  REQUIRE(quad.vertices[1] == Vec2{0.0, -1.0});
  REQUIRE(quad.vertices[2] == Vec2{0.0, 0.0});
  REQUIRE(quad.vertices[3] == Vec2{0.0, 1.0});
}

TEST_CASE("FocusUnderlineSystem::Update - grows with time and stops at full") {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto button = MakeFocusedButton(registry);
  FocusUnderlineSystem::Update(registry, 0.0, button, kConfig);
  const auto underline = OnlyUnderline(registry);

  FocusUnderlineSystem::Update(registry, 0.1, none, kConfig);
  const double early = HalfWidthOf(registry, underline);
  FocusUnderlineSystem::Update(registry, 0.2, none, kConfig);
  const double middle = HalfWidthOf(registry, underline);
  REQUIRE(early > 0.0);
  REQUIRE(middle > early);
  REQUIRE(middle < kConfig.halfWidth);

  // growDuration（0.5）を超えても半幅は超えない
  FocusUnderlineSystem::Update(registry, 0.2, none, kConfig);
  REQUIRE(HalfWidthOf(registry, underline) == Approx(kConfig.halfWidth));
  FocusUnderlineSystem::Update(registry, 1.0, none, kConfig);
  REQUIRE(HalfWidthOf(registry, underline) == Approx(kConfig.halfWidth));
}

TEST_CASE(
    "FocusUnderlineSystem::Update - moving focus replaces the underline"
) {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto first = MakeFocusedButton(registry, Vec2{100.0, 100.0});
  FocusUnderlineSystem::Update(registry, 0.0, first, kConfig);

  // 選択を first から second へ移す
  const auto second = MakeFocusedButton(registry, Vec2{100.0, 200.0});
  registry.remove<Focused>(first);
  FocusUnderlineSystem::Update(registry, 0.0, second, kConfig);

  const auto underline = OnlyUnderline(registry);
  REQUIRE(registry.get<Hierarchy>(underline).parent() == second);
}

TEST_CASE(
    "FocusUnderlineSystem::Update - clearing focus removes the underline"
) {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto button = MakeFocusedButton(registry);
  FocusUnderlineSystem::Update(registry, 0.0, button, kConfig);
  REQUIRE(registry.view<FocusUnderline>().size() == 1);

  registry.remove<Focused>(button);
  FocusUnderlineSystem::Update(registry, 0.0, none, kConfig);

  REQUIRE(registry.view<FocusUnderline>().empty());
}

TEST_CASE("FocusUnderlineSystem::Update - without a move keeps the underline") {
  entt::registry registry;
  HierarchySystem::Connect(registry);
  const auto button = MakeFocusedButton(registry);
  FocusUnderlineSystem::Update(registry, 0.0, button, kConfig);
  const auto underline = OnlyUnderline(registry);

  FocusUnderlineSystem::Update(registry, 0.1, none, kConfig);

  REQUIRE(OnlyUnderline(registry) == underline);
}

#endif
