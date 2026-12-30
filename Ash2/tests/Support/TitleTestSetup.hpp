#pragma once
#ifdef _DEBUG
#include <entt/entt.hpp>

#include "Component/Drawable.hpp"
#include "Component/Menu.hpp"
#include "Config/AnimationData.hpp"
#include "Config/TextCatalog.hpp"
#include "Config/TitleConfig.hpp"
#include "System/HierarchySystem.hpp"

/// @brief タイトル画面のテストで使う準備
namespace TitleTest {

inline const ColorF kBackgroundColor{0.9};
inline const ColorF kSkyColor{0.05};
inline const ColorF kSurfaceLineColor{0.1};
inline const ColorF kPlantColor{0.3};
inline const ColorF kButtonNormalColor{0.5};
inline const ColorF kButtonFocusedColor{0.1, 0.2, 0.3};
inline const ColorF kUnderlineColor{0.25, 0.5, 0.75};
inline constexpr double kBubbleInterval = 1.0;

/// @brief タイトルのフェーズが読む設定を ctx に積む
inline void SetupContext(entt::registry& registry) {
  // 本番と同じく、破棄で親子のつながりを外す
  HierarchySystem::Connect(registry);
  registry.ctx().emplace<TextCatalog>(
      TextDictionary{{U"start", U"はじめる"}, {U"quit", U"おわる"}},
      TextDictionary{}, Language::Japanese
  );
  AnimationDataRegistry animations;
  animations[U"player"] = AnimationData{
      .textureKey = U"assets/images/player.png",
      .size = Size{64, 64},
      .drawOffset = Vec2{0.0, 0.0},
      .clips = {{U"downed", AnimationClip{.row = 14, .count = 1, .speed = 5.0}}}
  };
  registry.ctx().emplace<AnimationDataRegistry>(std::move(animations));
  registry.ctx().emplace<TitleConfig>(TitleConfig{
      .logoY = 160.0,
      .menuY = 440.0,
      .menuSpacing = 60.0,
      .menuFadeDuration = 0.3,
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
      .focusBurst =
          {
              .count = 8,
              .cooldown = 0.5,
              .offsetX = {.min = 70.0, .max = 120.0},
              .popOffsetYMin = -8.0,
              .popOffsetYMax = 16.0,
              .rise = {.min = 1.0e6, .max = 1.0e6},
              .speed = {.min = 1.0, .max = 1.0},
              .radius = {.min = 2.5, .max = 5.5},
          },
      .dive =
          {
              .color = ColorF{0.0},
              .x = 500.0,
              .entryY = 500.0,
              .fallSpeed = 240.0,
              .sinkSpeed = 80.0,
              .slowdownTime = 0.3,
              .splashCount = 20,
              .trailInterval = 0.1,
              .bodyHalfWidth = 30.0,
              .bodyHeight = 28.0,
              .popSpread = 8.0,
              .rise = {.min = 60.0, .max = 180.0},
              .speed = {.min = 100.0, .max = 220.0},
              .radius = {.min = 7.0, .max = 15.0},
              .sparkSplash =
                  {
                      .count = 5,
                      .speed = {.min = 100.0, .max = 200.0},
                      .angle = 45.0,
                      .slowdownTime = 0.2,
                      .size = {.min = 1.0, .max = 2.0},
                  },
          },
      .diveRipple = {
          .color = ColorF{0.1},
          .life = 2.5,
          .startRadius = 40.0,
          .endRadius = 330.0,
          .aspect = 0.3,
          .thickness = 4.0,
          .farScale = 0.35,
      },
  });
}

/// @brief ラベルの文字列からメニューのボタンを探す
inline entt::entity FindButton(
    const entt::registry& registry, StringView label
) {
  for (const auto entity : registry.view<const Button, const Drawable>()) {
    const auto& drawable = registry.get<const Drawable>(entity);
    if (std::get<TextDrawable>(drawable).text.str() == label) return entity;
  }
  return entt::null;
}

}  // namespace TitleTest

#endif
