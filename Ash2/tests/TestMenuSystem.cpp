#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/DrawPos.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"
#include "Factory/MenuFactory.hpp"
#include "System/MenuSystem.hpp"

namespace {

/// 上下2ボタンのメニュー。upper は (100, 100)、lower は (100, 200)、大きさは
/// 100x40
struct TestMenu {
  entt::entity menu;
  entt::entity upper;
  entt::entity lower;
};

constexpr Vec2 kUpperPos{100.0, 100.0};
constexpr Vec2 kLowerPos{100.0, 200.0};
constexpr Vec2 kNowhere{500.0, 500.0};

/// @brief 上のボタンを既定とするメニューを作る
/// @note upper の down は lower、lower の up は upper。lower の down は null
TestMenu MakeMenu(entt::registry& registry) {
  const TestMenu m{
      .menu = registry.create(),
      .upper = registry.create(),
      .lower = registry.create(),
  };
  MenuFactory::SetupMenu(registry, m.menu, m.upper);
  MenuFactory::SetupButton(
      registry, m.upper, m.menu,
      {.pos = kUpperPos, .size = SizeF{100.0, 40.0}, .down = m.lower}
  );
  MenuFactory::SetupButton(
      registry, m.lower, m.menu,
      {.pos = kLowerPos, .size = SizeF{100.0, 40.0}, .up = m.upper}
  );
  return m;
}

InputState Moved(Vec2 pos) {
  return InputState{.pointerPos = pos, .pointerMoved = pos};
}

bool IsFocused(const entt::registry& registry, entt::entity entity) {
  return registry.all_of<Focused>(entity);
}

}  // namespace

TEST_CASE("MenuSystem - cursor moved onto a button focuses it") {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  const auto result = MenuSystem::Update(registry, Moved(kLowerPos), m.menu);

  REQUIRE_FALSE(result.pressed.has_value());
  REQUIRE(IsFocused(registry, m.lower));
  REQUIRE_FALSE(IsFocused(registry, m.upper));
}

TEST_CASE("MenuSystem - cursor moved onto empty space clears focus") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  (void)MenuSystem::Update(registry, Moved(kNowhere), m.menu);

  REQUIRE_FALSE(IsFocused(registry, m.upper));
  REQUIRE_FALSE(IsFocused(registry, m.lower));
}

TEST_CASE("MenuSystem - a still cursor does not take back the focus") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);
  // パッドで下へ移す
  (void)MenuSystem::Update(
      registry, InputState{.navigate = NavDirection::Down}, m.menu
  );
  REQUIRE(IsFocused(registry, m.lower));

  // カーソルは上のボタンの上で止まっている（pointerMoved は none）
  (void)MenuSystem::Update(
      registry, InputState{.pointerPos = kUpperPos}, m.menu
  );

  REQUIRE(IsFocused(registry, m.lower));
  REQUIRE_FALSE(IsFocused(registry, m.upper));
}

TEST_CASE(
    "MenuSystem - navigate without focus selects the default button only"
) {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  (void)MenuSystem::Update(
      registry, InputState{.navigate = NavDirection::Down}, m.menu
  );

  REQUIRE(IsFocused(registry, m.upper));
  REQUIRE_FALSE(IsFocused(registry, m.lower));
}

TEST_CASE("MenuSystem - navigate with focus moves to the destination") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  (void)MenuSystem::Update(
      registry, InputState{.navigate = NavDirection::Down}, m.menu
  );

  REQUIRE(IsFocused(registry, m.lower));
  REQUIRE_FALSE(IsFocused(registry, m.upper));
}

TEST_CASE("MenuSystem - navigate toward a null destination keeps the focus") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kLowerPos), m.menu);

  (void)MenuSystem::Update(
      registry, InputState{.navigate = NavDirection::Down}, m.menu
  );

  REQUIRE(IsFocused(registry, m.lower));
}

TEST_CASE("MenuSystem - confirm without focus returns none") {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  const auto result =
      MenuSystem::Update(registry, InputState{.confirmDown = true}, m.menu);

  REQUIRE_FALSE(result.pressed.has_value());
}

TEST_CASE("MenuSystem - confirm with focus returns the focused button") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kLowerPos), m.menu);

  const auto result =
      MenuSystem::Update(registry, InputState{.confirmDown = true}, m.menu);

  REQUIRE(result.pressed.has_value());
  REQUIRE(*result.pressed == m.lower);
}

TEST_CASE(
    "MenuSystem - click returns the button under the pointer and focuses it"
) {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  // パッドで上を選んだ後、下のボタンをクリックする
  (void)MenuSystem::Update(
      registry, InputState{.navigate = NavDirection::Down}, m.menu
  );

  const auto result = MenuSystem::Update(
      registry, InputState{.pointerPos = kLowerPos, .clickDown = true}, m.menu
  );

  REQUIRE(result.pressed.has_value());
  REQUIRE(*result.pressed == m.lower);
  REQUIRE(IsFocused(registry, m.lower));
  REQUIRE_FALSE(IsFocused(registry, m.upper));
}

TEST_CASE("MenuSystem - click on empty space returns none") {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  const auto result = MenuSystem::Update(
      registry, InputState{.pointerPos = kNowhere, .clickDown = true}, m.menu
  );

  REQUIRE_FALSE(result.pressed.has_value());
}

TEST_CASE("MenuSystem - move and click in the same frame updates focus first") {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  const auto result = MenuSystem::Update(
      registry,
      InputState{
          .pointerPos = kLowerPos,
          .clickDown = true,
          .pointerMoved = kLowerPos,
      },
      m.menu
  );

  REQUIRE(result.pressed.has_value());
  REQUIRE(*result.pressed == m.lower);
  REQUIRE(IsFocused(registry, m.lower));
}

TEST_CASE("MenuSystem - focus moving to another button reports it") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  const auto result = MenuSystem::Update(registry, Moved(kLowerPos), m.menu);

  REQUIRE(result.focusEntered.has_value());
  REQUIRE(*result.focusEntered == m.lower);
}

TEST_CASE("MenuSystem - focus appearing from none reports the button") {
  entt::registry registry;
  const auto m = MakeMenu(registry);

  const auto result = MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  REQUIRE(result.focusEntered.has_value());
  REQUIRE(*result.focusEntered == m.upper);
}

TEST_CASE("MenuSystem - focus cleared to none reports nothing") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  const auto result = MenuSystem::Update(registry, Moved(kNowhere), m.menu);

  REQUIRE_FALSE(result.focusEntered.has_value());
}

TEST_CASE("MenuSystem - moving within the same button reports nothing") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  // 同じボタンの上でカーソルが動いた
  const auto result =
      MenuSystem::Update(registry, Moved(kUpperPos + Vec2{5.0, 5.0}), m.menu);

  REQUIRE_FALSE(result.focusEntered.has_value());
  REQUIRE(IsFocused(registry, m.upper));
}

TEST_CASE("MenuSystem - leaving and returning in one frame reports nothing") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  // 移動で下へ選択が移り、クリックで上へ戻る
  const auto result = MenuSystem::Update(
      registry,
      InputState{
          .pointerPos = kUpperPos,
          .navigate = NavDirection::Down,
          .clickDown = true,
      },
      m.menu
  );

  REQUIRE_FALSE(result.focusEntered.has_value());
  REQUIRE(IsFocused(registry, m.upper));
}

TEST_CASE("MenuSystem - does not touch Focused of another menu") {
  entt::registry registry;
  const auto a = MakeMenu(registry);
  const auto b = MakeMenu(registry);
  (void)MenuSystem::Update(registry, Moved(kUpperPos), b.menu);
  REQUIRE(IsFocused(registry, b.upper));

  (void)MenuSystem::Update(registry, Moved(kLowerPos), a.menu);

  REQUIRE(IsFocused(registry, a.lower));
  REQUIRE(IsFocused(registry, b.upper));
}

TEST_CASE("MenuSystem - navigate toward a non-child destination throws") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  registry.get<Button>(m.upper).down = registry.create();
  (void)MenuSystem::Update(registry, Moved(kUpperPos), m.menu);

  REQUIRE_THROWS_AS(
      MenuSystem::Update(
          registry, InputState{.navigate = NavDirection::Down}, m.menu
      ),
      Error
  );
}

TEST_CASE("MenuSystem - a child without Button throws on cursor move") {
  entt::registry registry;
  const auto m = MakeMenu(registry);
  const entt::entity broken = registry.create();
  registry.emplace<DrawPos>(broken);
  Hierarchy::Attach(registry, m.menu, broken);

  REQUIRE_THROWS_AS(
      MenuSystem::Update(registry, Moved(kNowhere), m.menu), Error
  );
}

#endif
