#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Bubble.hpp"
#include "Component/Diver.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/FadeOut.hpp"
#include "Component/Menu.hpp"
#include "Component/Ripple.hpp"
#include "Component/Spark.hpp"
#include "Config/ScenarioData.hpp"
#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/PhaseLoaders.hpp"
#include "Phase/TitleMenuPhase.hpp"
#include "Phase/TitlePhase.hpp"
#include "System/BubbleSystem.hpp"
#include "System/RippleSystem.hpp"
#include "System/SparkSystem.hpp"
#include "tests/Support/TitleTestSetup.hpp"

namespace {

/// @brief 設定を ctx に積んだ registry で TitlePhase を push 済みにする
void PushTitle(entt::registry& registry, TitlePhase& phase) {
  TitleTest::SetupContext(registry);
  phase.onAfterPush(registry);
}

/// @brief 開始演出のセクションを持つシナリオを ctx に積む
void SetScenario(entt::registry& registry, Array<ScenarioStep> steps) {
  ScenarioData scenario;
  scenario.sections[String{kTitleStartSectionName}] = std::move(steps);
  registry.ctx().emplace<ScenarioData>(std::move(scenario));
}

/// @brief title_fall を積むだけの手順
Array<ScenarioStep> DiveSteps() {
  constexpr std::string_view kToml =
      "[[TitleStart]]\n"
      "action = \"push\"\n"
      "phase = \"title_fall\"\n";
  const TOMLReader reader{MemoryViewReader{kToml.data(), kToml.size()}};
  return ScenarioData::FromToml(reader, GetPhaseLoaders())
      .sections.at(String{kTitleStartSectionName});
}

FrameData WithInput(const InputState& input) {
  return FrameData{.dt = 1.0 / 60.0, .input = input};
}

/// @brief 「はじめる」をクリックした1フレームを進める
PhaseCommand ClickStart(entt::registry& registry, TitlePhase& phase) {
  const auto pos =
      registry.get<DrawPos>(TitleTest::FindButton(registry, U"はじめる")).pos;
  return phase.update(
      registry, WithInput(InputState{.pointerPos = pos, .clickDown = true})
  );
}

}  // namespace

TEST_CASE("TitlePhase::onAfterPush - shows the menu") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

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
    if (color == TitleTest::kBackgroundColor) {
      background = drawPos;
    } else if (color == TitleTest::kSurfaceLineColor) {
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
    if (color == TitleTest::kSkyColor) {
      sky = entity;
    } else if (color == TitleTest::kBackgroundColor) {
      background = registry.get<const DrawPos>(entity);
    } else if (color == TitleTest::kSurfaceLineColor) {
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
    if (registry.get<const DrawColor>(entity).color != TitleTest::kPlantColor)
      continue;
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
    if (color == TitleTest::kSkyColor) {
      sky = registry.get<const DrawPos>(entity);
    } else if (color == TitleTest::kPlantColor) {
      plant = registry.get<const DrawPos>(entity);
    }
  }

  REQUIRE(sky.has_value());
  REQUIRE(plant.has_value());
  // 同じ層で、空より植物の方が手前
  REQUIRE(sky.value().layer == plant.value().layer);
  REQUIRE(sky.value().depth > plant.value().depth);
}

TEST_CASE("TitlePhase::update - clicking start removes the menu") {
  entt::registry registry;
  SetScenario(registry, {});
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto command = ClickStart(registry, phase);

  REQUIRE(std::holds_alternative<PhaseCommand::None>(command.value()));
  REQUIRE(registry.view<Menu>().empty());
  REQUIRE(registry.view<Button>().empty());
}

TEST_CASE("TitlePhase::update - the menu fades out after clicking start") {
  entt::registry registry;
  SetScenario(registry, DiveSteps());
  TitlePhase phase;
  PushTitle(registry, phase);
  (void)ClickStart(registry, phase);
  REQUIRE_FALSE(registry.view<FadeOut>().empty());

  (void)phase.update(
      registry,
      FrameData{.dt = registry.ctx().get<TitleConfig>().menuFadeDuration}
  );

  REQUIRE(registry.view<FadeOut>().empty());
}

TEST_CASE("TitlePhase::update - pops when the start scenario runs out") {
  entt::registry registry;
  SetScenario(registry, {});
  TitlePhase phase;
  PushTitle(registry, phase);
  (void)ClickStart(registry, phase);

  const auto command = phase.update(registry, WithInput(InputState{}));

  REQUIRE(std::holds_alternative<PhaseCommand::Pop>(command.value()));
}

TEST_CASE("TitlePhase::update - the diver keeps falling during the scenario") {
  entt::registry registry;
  SetScenario(registry, DiveSteps());
  TitlePhase phase;
  PushTitle(registry, phase);
  (void)ClickStart(registry, phase);
  // シナリオが title_fall を積み、主人公が現れる
  (void)phase.update(registry, WithInput(InputState{}));
  REQUIRE(registry.view<Diver>().size() == 1);
  const auto diver = registry.view<Diver>().front();
  const double startY = registry.get<DrawPos>(diver).pos.y;

  const auto command = phase.update(registry, WithInput(InputState{}));

  REQUIRE(std::holds_alternative<PhaseCommand::None>(command.value()));
  REQUIRE(registry.get<DrawPos>(diver).pos.y > startY);
}

TEST_CASE("TitlePhase::update - clicking quit returns Exit") {
  entt::registry registry;
  TitlePhase phase;
  PushTitle(registry, phase);

  const auto pos =
      registry.get<DrawPos>(TitleTest::FindButton(registry, U"おわる")).pos;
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
  constexpr double kStep = TitleTest::kBubbleInterval / 100.0;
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

TEST_CASE("TitlePhase::onBeforePop - destroys everything during the dive") {
  entt::registry registry;
  SetScenario(registry, DiveSteps());
  TitlePhase phase;
  PushTitle(registry, phase);
  (void)ClickStart(registry, phase);
  (void)phase.update(registry, WithInput(InputState{}));
  REQUIRE_FALSE(registry.view<Diver>().empty());
  REQUIRE_FALSE(registry.view<FadeOut>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Diver>().empty());
  REQUIRE(registry.view<DrawPos>().empty());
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
      registry, {SurfacePoint{.pos = Vec2{100.0, 400.0}, .depthRate = 0.5}},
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
      {SurfacePoint{.pos = Vec2{100.0, 400.0}, .depthRate = 0.5}},
      registry.ctx().get<TitleConfig>().spark
  );
  REQUIRE_FALSE(registry.view<Spark>().empty());

  phase.onBeforePop(registry);

  REQUIRE(registry.view<Spark>().empty());
  REQUIRE(registry.view<DrawPos>().empty());
}

#endif
