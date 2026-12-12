#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Bubble.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/FocusColor.hpp"
#include "Component/FocusUnderline.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"
#include "Component/Ripple.hpp"
#include "Component/Spark.hpp"
#include "Config/TextCatalog.hpp"
#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/TitlePhase.hpp"
#include "System/BubbleSystem.hpp"
#include "System/HierarchySystem.hpp"
#include "System/RippleSystem.hpp"
#include "System/SparkSystem.hpp"

namespace {

const ColorF kBackgroundColor{0.9};
const ColorF kSkyColor{0.05};
const ColorF kSurfaceLineColor{0.1};
const ColorF kPlantColor{0.3};
const ColorF kButtonNormalColor{0.5};
const ColorF kButtonFocusedColor{0.1, 0.2, 0.3};
const ColorF kUnderlineColor{0.25, 0.5, 0.75};
constexpr double kBubbleInterval = 1.0;

/// @brief TitleConfig を ctx に積んだ registry で TitlePhase を push 済みにする
void PushTitle(entt::registry& registry, TitlePhase& phase) {
  // 本番と同じく、破棄で親子のつながりを外す
  HierarchySystem::Connect(registry);
  registry.ctx().emplace<TextCatalog>(
      TextDictionary{{U"start", U"はじめる"}, {U"quit", U"おわる"}},
      TextDictionary{}, Language::Japanese
  );
  registry.ctx().emplace<TitleConfig>(TitleConfig{
      .logoY = 160.0,
      .menuY = 440.0,
      .menuSpacing = 60.0,
      .buttonWidth = 200.0,
      .buttonHeight = 48.0,
      .backgroundColor = kBackgroundColor,
      .skyColor = kSkyColor,
      .surfaceLineColor = kSurfaceLineColor,
      .logoColor = ColorF{0.2},
      .buttonNormalColor = kButtonNormalColor,
      .buttonFocusedColor = kButtonFocusedColor,
      .startLabel = {.id = U"start"},
      .quitLabel = {.id = U"quit"},
      .surfaceY = 360.0,
      .surfaceLineWidth = 1.5,
      .plantColor = kPlantColor,
      .plantStemWidth = 3.0,
      .plantSpreadAmplitude = 0.45,
      .plantStems = {{.dx = -9.0, .height = 36.0}, {.dx = 9.0, .height = 28.0}},
      .plants = {{.x = 90.0, .period = 8.0, .offset = 0.25}},
      // 泡が途中で割れて数が変わらないよう、昇る距離を大きく速さを小さくする
      .bubble =
          {
              .color = ColorF{0.6},
              .interval = kBubbleInterval,
              .intervalJitter = 0.5,
              .popMargin = 5.0,
              .farScale = 0.35,
              .popAlpha = 0.8,
              .rise = 1.0e6,
              .speed = 1.0,
              .radius = 5.0,
          },
      .ripple =
          {
              .color = ColorF{0.4},
              .life = 3.6,
              .startRadius = 6.0,
              .endRadius = 80.0,
              .aspect = 0.3,
              .thickness = 2.0,
              .farScale = 0.35,
          },
      .spark =
          {
              .color = ColorF{1.0},
              .shadowColor = ColorF{1.0, 0.25, 0.05},
              .radius = 2.0,
              .blur = 10.0,
              .spread = 2.0,
              .farScale = 0.35,
              .riseSpeed = {.min = 25.0, .max = 40.0},
              .swayAmplitude = {.min = 8.0, .max = 16.0},
              .swayPeriod = {.min = 4.5, .max = 7.0},
              .offscreenMargin = 20.0,
          },
      .focusUnderline =
          {
              .offsetY = 20.0,
              .halfWidth = 70.0,
              .thickness = 2.0,
              .growDuration = 0.25,
              .color = kUnderlineColor,
          },
      // 泡と同じく、途中で割れて数が変わらないよう遅くする
      .focusBurst = {
          .count = 8,
          .cooldown = 0.5,
          .offsetX = {.min = 70.0, .max = 120.0},
          .popOffsetYMin = -8.0,
          .popOffsetYMax = 16.0,
          .rise = {.min = 1.0e6, .max = 1.0e6},
          .speed = {.min = 1.0, .max = 1.0},
          .radius = {.min = 2.5, .max = 5.5},
      },
  });
  phase.onAfterPush(registry);
}

/// @brief ラベルの文字列からメニューのボタンを探す
entt::entity FindButton(const entt::registry& registry, StringView label) {
  for (const auto entity : registry.view<const Button, const Drawable>()) {
    const auto& drawable = registry.get<const Drawable>(entity);
    if (std::get<TextDrawable>(drawable).text.str() == label) return entity;
  }
  return entt::null;
}

FrameData WithInput(const InputState& input) {
  return FrameData{.dt = 1.0 / 60.0, .input = input};
}

}  // namespace

TEST_CASE("TitlePhase::onAfterPush - creates a menu with two buttons") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto start = FindButton(registry, U"はじめる");
  const auto quit = FindButton(registry, U"おわる");
  REQUIRE(start != entt::entity{entt::null});
  REQUIRE(quit != entt::entity{entt::null});
  REQUIRE(registry.get<Button>(start).down == quit);
  REQUIRE(registry.get<Button>(quit).up == start);
  REQUIRE_FALSE(registry.view<Menu>().empty());
}

TEST_CASE("TitlePhase::onAfterPush - creates background behind surface line") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  // kBackground の矩形を、色（設定値）で背景と水面線に見分ける
  Optional<DrawPos> background;
  Optional<DrawPos> surfaceLine;
  for (const auto entity :
       registry.view<const DrawPos, const Drawable, const DrawColor>()) {
    const auto& drawPos = registry.get<const DrawPos>(entity);
    if (drawPos.layer != DrawLayer::kBackground) continue;
    REQUIRE(
        std::holds_alternative<RectDrawable>(
            registry.get<const Drawable>(entity)
        )
    );
    const auto color = registry.get<const DrawColor>(entity).color;
    if (color == kBackgroundColor) {
      background = drawPos;
    } else if (color == kSurfaceLineColor) {
      surfaceLine = drawPos;
    }
  }

  REQUIRE(background.has_value());
  REQUIRE(surfaceLine.has_value());
  REQUIRE(background.value().depth > surfaceLine.value().depth);
}

TEST_CASE("TitlePhase::onAfterPush - sky covers the area above the surface") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  Optional<entt::entity> sky;
  Optional<DrawPos> background;
  Optional<DrawPos> surfaceLine;
  for (const auto entity :
       registry.view<const DrawPos, const Drawable, const DrawColor>()) {
    const auto color = registry.get<const DrawColor>(entity).color;
    if (color == kSkyColor) {
      sky = entity;
    } else if (color == kBackgroundColor) {
      background = registry.get<const DrawPos>(entity);
    } else if (color == kSurfaceLineColor) {
      surfaceLine = registry.get<const DrawPos>(entity);
    }
  }

  REQUIRE(sky.has_value());
  const auto& drawPos = registry.get<const DrawPos>(sky.value());
  const auto& rect =
      std::get<RectDrawable>(registry.get<const Drawable>(sky.value()));
  REQUIRE(drawPos.layer == DrawLayer::kBackground);
  REQUIRE(drawPos.pos == Vec2{0.0, 0.0});
  REQUIRE(rect.anchor == DrawAnchor::TopLeft);
  // 上端から水面まで、画面の幅いっぱいを覆う
  REQUIRE(rect.size == SizeF{static_cast<double>(Scene::Width()), 360.0});
  // 背景より手前、水面線より奥
  REQUIRE(background.value().depth > drawPos.depth);
  REQUIRE(drawPos.depth > surfaceLine.value().depth);
}

TEST_CASE(
    "TitlePhase::onAfterPush - draws plants between background and surface line"
) {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  size_t stemCount = 0;
  for (const auto entity :
       registry.view<const DrawPos, const Drawable, const DrawColor>()) {
    if (registry.get<const DrawColor>(entity).color != kPlantColor) continue;
    ++stemCount;
    const auto& drawPos = registry.get<const DrawPos>(entity);
    REQUIRE(drawPos.layer == DrawLayer::kBackground);
    REQUIRE(drawPos.depth > 0.0);
    REQUIRE(drawPos.depth < 1.0);
  }
  REQUIRE(stemCount == 2);
}

TEST_CASE("TitlePhase::onAfterPush - plants are drawn in front of the sky") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  Optional<DrawPos> sky;
  Optional<DrawPos> plant;
  for (const auto entity :
       registry.view<const DrawPos, const Drawable, const DrawColor>()) {
    const auto color = registry.get<const DrawColor>(entity).color;
    if (color == kSkyColor) {
      sky = registry.get<const DrawPos>(entity);
    } else if (color == kPlantColor) {
      plant = registry.get<const DrawPos>(entity);
    }
  }

  REQUIRE(sky.has_value());
  REQUIRE(plant.has_value());
  // 同じ層で、空より植物の方が手前
  REQUIRE(sky.value().layer == plant.value().layer);
  REQUIRE(sky.value().depth > plant.value().depth);
}

TEST_CASE("TitlePhase::update - navigate focuses the start button") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto command = phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  const auto start = FindButton(registry, U"はじめる");
  const auto quit = FindButton(registry, U"おわる");
  REQUIRE(std::holds_alternative<PhaseCommand::None>(command.value()));
  REQUIRE(registry.all_of<Focused>(start));
  REQUIRE(registry.get<DrawColor>(start).color == kButtonFocusedColor);
  REQUIRE(registry.get<DrawColor>(quit).color == kButtonNormalColor);
}

TEST_CASE("TitlePhase::update - focusing a button adds an underline to it") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  REQUIRE(registry.view<FocusUnderline>().empty());

  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  const auto start = FindButton(registry, U"はじめる");
  REQUIRE(registry.view<FocusUnderline>().size() == 1);
  for (const auto entity : registry.view<FocusUnderline>()) {
    REQUIRE(registry.get<Hierarchy>(entity).parent() == start);
    REQUIRE(registry.get<DrawColor>(entity).color == kUnderlineColor);
  }
}

TEST_CASE("TitlePhase::update - focusing a button spawns burst bubbles") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  (void)phase.update(
      registry, WithInput(InputState{.navigate = NavDirection::Down})
  );

  // 周期の泡が1つと、選択の泡が8つ
  REQUIRE(registry.view<Bubble>().size() == 9);
}

TEST_CASE("TitlePhase::update - burst bubbles wait for the cooldown") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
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

TEST_CASE("TitlePhase::update - clicking start returns Push") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto pos = registry.get<DrawPos>(FindButton(registry, U"はじめる")).pos;
  const auto command = phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );

  REQUIRE(std::holds_alternative<PhaseCommand::Push>(command.value()));
}

TEST_CASE("TitlePhase::update - clicking quit returns Exit") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto pos = registry.get<DrawPos>(FindButton(registry, U"おわる")).pos;
  const auto command = phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );

  REQUIRE(std::holds_alternative<PhaseCommand::Exit>(command.value()));
}

TEST_CASE("TitlePhase::update - spawns one bubble on the first update") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  REQUIRE(registry.view<Bubble>().empty());

  (void)phase.update(registry, WithInput(InputState{}));

  REQUIRE(registry.view<Bubble>().size() == 1);
}

TEST_CASE("TitlePhase::update - spawns the next bubble within the jitter") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  // 時間を進めずに最初の1つを出し、次までの間隔だけを測る
  (void)phase.update(registry, FrameData{.dt = 0.0});
  REQUIRE(registry.view<Bubble>().size() == 1);

  // 間隔の 0.5 倍より前は出ない
  constexpr double kStep = kBubbleInterval / 100.0;
  for (int32 i = 0; i < 49; ++i) {
    (void)phase.update(registry, FrameData{.dt = kStep});
  }
  REQUIRE(registry.view<Bubble>().size() == 1);

  // 間隔の 1.5 倍までには出る
  for (int32 i = 49; i < 151; ++i) {
    (void)phase.update(registry, FrameData{.dt = kStep});
  }
  REQUIRE(registry.view<Bubble>().size() >= 2);
}

TEST_CASE(
    "TitlePhase::onBeforePop - destroys the background, the logo and the menu"
) {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  phase.onBeforePop(registry);

  REQUIRE(registry.view<DrawPos>().empty());
  REQUIRE(registry.view<Menu>().empty());
}

TEST_CASE("TitlePhase::onBeforePop - destroys the bubbles") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  (void)phase.update(registry, WithInput(InputState{}));
  REQUIRE_FALSE(registry.view<Bubble>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Bubble>().empty());
  REQUIRE(registry.view<DrawPos>().empty());
}

TEST_CASE("TitlePhase::onBeforePop - destroys the ripples") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  RippleSystem::Spawn(
      registry, {BubblePop{.pos = Vec2{100.0, 400.0}, .depthRate = 0.5}},
      registry.ctx().get<TitleConfig>().ripple
  );
  REQUIRE_FALSE(registry.view<Ripple>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Ripple>().empty());
  REQUIRE(registry.view<DrawPos>().empty());
}

TEST_CASE("TitlePhase::onBeforePop - destroys the sparks") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);
  SparkSystem::Spawn(
      registry, FrameData{},
      {BubblePop{.pos = Vec2{100.0, 400.0}, .depthRate = 0.5}},
      registry.ctx().get<TitleConfig>().spark
  );
  REQUIRE_FALSE(registry.view<Spark>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Spark>().empty());
  REQUIRE(registry.view<DrawPos>().empty());
}

#endif
