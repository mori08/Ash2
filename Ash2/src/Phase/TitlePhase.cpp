#include "Phase/TitlePhase.hpp"

#include "Component/Bubble.hpp"
#include "Component/Diver.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/FadeOut.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Ripple.hpp"
#include "Component/Spark.hpp"
#include "Config/TitleConfig.hpp"
#include "Factory/PlantFactory.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/TitleMenuPhase.hpp"
#include "System/BubbleSystem.hpp"
#include "System/DiverSystem.hpp"
#include "System/FadeOutSystem.hpp"
#include "System/PlantSwaySystem.hpp"
#include "System/RippleSystem.hpp"
#include "System/SparkSystem.hpp"

namespace {
constexpr StringView kLogoTextureKey = U"assets/images/logo.png";
/// 空の depth。背景（1.0）より手前、植物（0.5）より奥
constexpr double kSkyDepth = 0.75;
}  // namespace

void TitlePhase::onAfterPush(entt::registry& registry) {
  const auto& config = registry.ctx().get<TitleConfig>();

  // 前後は生成順でなく depth で決める（背景が奥）
  m_background = registry.create();
  registry.emplace<DrawPos>(
      m_background,
      DrawPos{
          .pos = Vec2{0.0, 0.0}, .layer = DrawLayer::kBackground, .depth = 1.0
      }
  );
  registry.emplace<Drawable>(
      m_background,
      RectDrawable{.size = SizeF{Scene::Size()}, .anchor = DrawAnchor::TopLeft}
  );
  registry.emplace<DrawColor>(
      m_background, DrawColor{.color = config.backgroundColor}
  );

  m_sky = registry.create();
  registry.emplace<DrawPos>(
      m_sky,
      DrawPos{
          .pos = Vec2{0.0, 0.0},
          .layer = DrawLayer::kBackground,
          .depth = kSkyDepth
      }
  );
  registry.emplace<Drawable>(
      m_sky,
      RectDrawable{
          .size = SizeF{static_cast<double>(Scene::Width()), config.surfaceY},
          .anchor = DrawAnchor::TopLeft
      }
  );
  registry.emplace<DrawColor>(m_sky, DrawColor{.color = config.skyColor});

  m_surfaceLine = registry.create();
  registry.emplace<DrawPos>(
      m_surfaceLine,
      DrawPos{
          .pos = Vec2{Scene::CenterF().x, config.surfaceY},
          .layer = DrawLayer::kBackground,
          .depth = 0.0
      }
  );
  registry.emplace<Drawable>(
      m_surfaceLine,
      RectDrawable{
          .size =
              SizeF{
                  static_cast<double>(Scene::Width()), config.surfaceLineWidth
              },
          .anchor = DrawAnchor::Center
      }
  );
  registry.emplace<DrawColor>(
      m_surfaceLine, DrawColor{.color = config.surfaceLineColor}
  );

  m_plants.clear();
  for (const auto& plant : config.plants) {
    m_plants.push_back(PlantFactory::Create(registry, config, plant));
  }

  m_logo = registry.create();
  registry.emplace<DrawPos>(
      m_logo,
      DrawPos{
          .pos = Vec2{Scene::CenterF().x, config.logoY},
          .layer = DrawLayer::kHud
      }
  );
  registry.emplace<Drawable>(
      m_logo, TextureDrawable{.region = TextureAsset{kLogoTextureKey}}
  );
  registry.emplace<DrawColor>(m_logo, DrawColor{.color = config.logoColor});

  m_bubbleWait = 0.0;

  m_inner.emplace(std::make_unique<TitleMenuPhase>(), registry);
}

PhaseCommand TitlePhase::update(
    entt::registry& registry, const FrameData& frameData
) {
  updateBackground(registry, frameData);
  if (!m_inner) throw Error{U"積まれていない TitlePhase が更新された"};
  auto& inner = *m_inner;
  inner.update(registry, frameData);

  // 内側の Exit と Reset は内側のスタックにしか効かないため、外へはここで伝える
  if (inner.isExitRequested()) return PhaseCommand::Exit{};
  if (inner.isEmpty()) return PhaseCommand::Pop{};
  return PhaseCommand::None{};
}

void TitlePhase::onBeforePop(entt::registry& registry) {
  if (!m_inner) throw Error{U"積まれていない TitlePhase が取り出された"};
  auto& inner = *m_inner;
  inner.clear(registry);
  m_inner.reset();
  for (const auto plant : m_plants) {
    Hierarchy::DestroyWithChildren(registry, plant);
  }
  m_plants.clear();
  // 走査中に destroy しないよう、先に集める
  const auto fading =
      registry.view<FadeOut>() | std::ranges::to<Array<entt::entity>>();
  for (const auto entity : fading) {
    registry.destroy(entity);
  }
  const auto divers =
      registry.view<Diver>() | std::ranges::to<Array<entt::entity>>();
  for (const auto diver : divers) {
    registry.destroy(diver);
  }
  const auto bubbles =
      registry.view<Bubble>() | std::ranges::to<Array<entt::entity>>();
  for (const auto bubble : bubbles) {
    registry.destroy(bubble);
  }
  const auto ripples =
      registry.view<Ripple>() | std::ranges::to<Array<entt::entity>>();
  for (const auto ripple : ripples) {
    registry.destroy(ripple);
  }
  const auto sparks =
      registry.view<Spark>() | std::ranges::to<Array<entt::entity>>();
  for (const auto spark : sparks) {
    registry.destroy(spark);
  }
  registry.destroy(m_logo);
  m_logo = entt::null;
  registry.destroy(m_sky);
  m_sky = entt::null;
  registry.destroy(m_surfaceLine);
  m_surfaceLine = entt::null;
  registry.destroy(m_background);
  m_background = entt::null;
}

void TitlePhase::updateBackground(
    entt::registry& registry, const FrameData& frameData
) {
  const auto& config = registry.ctx().get<TitleConfig>();
  const auto& bubble = config.bubble;
  const RectF swamp = config.swampArea(Scene::Size());

  PlantSwaySystem::Update(registry, frameData.dt);
  FadeOutSystem::Update(registry, frameData.dt);

  m_bubbleWait -= frameData.dt;
  while (m_bubbleWait <= 0.0) {
    m_bubbleWait +=
        bubble.interval *
        frameData.random.range(
            1.0 - bubble.intervalJitter, 1.0 + bubble.intervalJitter
        );
    BubbleSystem::Spawn(registry, frameData, bubble, swamp);
  }
  const auto entries =
      DiverSystem::Update(registry, frameData, config.dive, bubble, swamp);
  const auto pops = BubbleSystem::Update(registry, frameData);

  // 生まれたフレームで時間を進めないよう、Update の後に Spawn する
  RippleSystem::Update(registry, frameData.dt);
  RippleSystem::Spawn(registry, pops, config.ripple);
  RippleSystem::Spawn(registry, entries, config.diveRipple);
  SparkSystem::Update(registry, frameData.dt);
  SparkSystem::Spawn(registry, frameData, pops, config.spark);
  for (const auto& entry : entries) {
    SparkSystem::SpawnSplash(
        registry, frameData, entry, config.dive.bodyHalfWidth, config.spark,
        config.dive.sparkSplash
    );
  }
}
