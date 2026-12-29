#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Bubble.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/FadeOut.hpp"
#include "Component/FocusColor.hpp"
#include "Component/FocusUnderline.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/TitleMenuPhase.hpp"
#include "tests/Support/TitleTestSetup.hpp"

namespace {

/// @brief 設定を ctx に積んだ registry で TitleMenuPhase を push 済みにする
void PushMenu(entt::registry& registry, TitleMenuPhase& phase) {
  TitleTest::SetupContext(registry);
  phase.onAfterPush(registry);
}

FrameData WithInput(const InputState& input) {
  return FrameData{.dt = 1.0 / 60.0, .input = input};
}

}  // namespace

TEST_CASE("TitleMenuPhase::onAfterPush - creates a menu with two buttons") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);

  const auto start = TitleTest::FindButton(registry, U"はじめる");
  const auto quit = TitleTest::FindButton(registry, U"おわる");
  REQUIRE(start != entt::entity{entt::null});
  REQUIRE(quit != entt::entity{entt::null});
  REQUIRE(registry.get<Button>(start).down == quit);
  REQUIRE(registry.get<Button>(quit).up == start);
  REQUIRE_FALSE(registry.view<Menu>().empty());
}

TEST_CASE("TitleMenuPhase::update - navigate focuses the start button") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);

  const auto command = phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  const auto start = TitleTest::FindButton(registry, U"はじめる");
  const auto quit = TitleTest::FindButton(registry, U"おわる");
  REQUIRE(std::holds_alternative<PhaseCommand::None>(command.value()));
  REQUIRE(registry.all_of<Focused>(start));
  REQUIRE(
      registry.get<DrawColor>(start).color == TitleTest::kButtonFocusedColor
  );
  REQUIRE(registry.get<DrawColor>(quit).color == TitleTest::kButtonNormalColor);
}

TEST_CASE(
    "TitleMenuPhase::update - focusing a button adds an underline to it"
) {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);
  REQUIRE(registry.view<FocusUnderline>().empty());

  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  const auto start = TitleTest::FindButton(registry, U"はじめる");
  REQUIRE(registry.view<FocusUnderline>().size() == 1);
  for (const auto entity : registry.view<FocusUnderline>()) {
    REQUIRE(registry.get<Hierarchy>(entity).parent() == start);
    REQUIRE(
        registry.get<DrawColor>(entity).color == TitleTest::kUnderlineColor
    );
  }
}

TEST_CASE("TitleMenuPhase::update - focusing a button spawns burst bubbles") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);

  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  REQUIRE(registry.view<Bubble>().size() == 8);
}

TEST_CASE("TitleMenuPhase::update - burst bubbles wait for the cooldown") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);
  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );
  const size_t afterFirst = registry.view<Bubble>().size();

  // クールダウン（0.5 秒）の間に選択を切り替えても、泡は増えない
  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );
  REQUIRE(registry.view<Bubble>().size() == afterFirst);

  // クールダウンが明けた後の切り替えでは、選択の泡が出る
  (void)phase.update(
      registry,
      FrameData{.dt = 0.6, .input = InputState{.navigate = NavDirection::Up}}
  );
  REQUIRE(registry.view<Bubble>().size() >= afterFirst + 8);
}

TEST_CASE("TitleMenuPhase::update - clicking start returns Reset") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);

  const auto pos =
      registry.get<DrawPos>(TitleTest::FindButton(registry, U"はじめる")).pos;
  const auto command = phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );

  REQUIRE(std::holds_alternative<PhaseCommand::Reset>(command.value()));
}

TEST_CASE("TitleMenuPhase - buttons and underline fade out after start") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);
  const auto start = TitleTest::FindButton(registry, U"はじめる");
  const auto quit = TitleTest::FindButton(registry, U"おわる");
  const auto pos = registry.get<DrawPos>(start).pos;
  (void)phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );

  phase.onBeforePop(registry);

  // メニューは片付くが、見た目だけが薄れる途中のものとして残る
  REQUIRE(registry.view<Menu>().empty());
  REQUIRE(registry.view<Button>().empty());
  REQUIRE(registry.all_of<FadeOut, DrawPos>(start));
  REQUIRE(registry.all_of<FadeOut, DrawPos>(quit));
  // 2つのボタンと、選択中の下線
  REQUIRE(registry.view<FadeOut>().size() == 3);
}

TEST_CASE("TitleMenuPhase::update - clicking quit returns Exit") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);

  const auto pos =
      registry.get<DrawPos>(TitleTest::FindButton(registry, U"おわる")).pos;
  const auto command = phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );

  REQUIRE(std::holds_alternative<PhaseCommand::Exit>(command.value()));
}

TEST_CASE("TitleMenuPhase::onBeforePop - destroys the menu and underlines") {
  entt::registry registry;
  TitleMenuPhase phase;
  PushMenu(registry, phase);
  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );
  REQUIRE_FALSE(registry.view<FocusUnderline>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Menu>().empty());
  REQUIRE(registry.view<Button>().empty());
  REQUIRE(registry.view<FocusUnderline>().empty());
}

#endif
