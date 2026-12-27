#include "System/VignetteSystem.hpp"

#include "Component/DrawColor.hpp"
#include "Component/Drawable.hpp"
#include "Component/Vignette.hpp"
#include "Config/VignetteConfig.hpp"

namespace {

/// @brief 変化の途中の濃さ
/// @param progress 変化の進み具合（0〜1）
[[nodiscard]] double StrengthAt(double from, double to, double progress) {
  // 大きさと同時に変えると、縁が黒くなる前に縮み、全体が暗くなって見える。
  // 濃くなるときは前半、薄くなるときは後半だけで変え、縁が動く間は黒く保つ
  const double t =
      (to > from) ? Min(progress * 2.0, 1.0) : Max(progress * 2.0 - 1.0, 0.0);
  return Math::Lerp(from, to, EaseInOutSine(t));
}

/// @brief 変化の途中を反映した、揺れを含まない今の見た目
[[nodiscard]] VignetteLook CurrentLook(
    const Vignette& vignette, const VignetteConfig& config
) {
  const VignetteLook& to = config.look(vignette.target);
  if (vignette.elapsed >= vignette.duration) {
    return to;
  }
  const VignetteLook& from = vignette.from;
  const double progress = vignette.elapsed / vignette.duration;
  const double t = EaseInOutSine(progress);
  return VignetteLook{
      .width = Math::Lerp(from.width, to.width, t),
      .height = Math::Lerp(from.height, to.height, t),
      .blur = Math::Lerp(from.blur, to.blur, t),
      .strength = StrengthAt(from.strength, to.strength, progress),
      .swayAmplitude = Math::Lerp(from.swayAmplitude, to.swayAmplitude, t),
      .swayPeriod = Math::Lerp(from.swayPeriod, to.swayPeriod, t),
  };
}

}  // namespace

void VignetteSystem::Update(entt::registry& registry, double dt) {
  const auto& config = registry.ctx().get<VignetteConfig>();
  for (auto&& [entity, vignette, drawable, color] :
       registry.view<Vignette, Drawable, DrawColor>().each()) {
    vignette.elapsed = Min(vignette.elapsed + dt, vignette.duration);
    const VignetteLook look = CurrentLook(vignette, config);

    // 経過時間から位相を計算すると、周期が変化している間に跳ぶため積み上げる
    vignette.swayPhase =
        Math::Fraction(vignette.swayPhase + dt / look.swayPeriod);
    const double sway =
        look.swayAmplitude * Math::Sin(vignette.swayPhase * Math::TwoPi);

    drawable = VignetteDrawable{
        .size = SizeF{look.width + sway, Max(look.height + sway, 0.0)},
        .blur = look.blur
    };
    color.color.a = look.strength;
  }
}

void VignetteSystem::StartTransition(
    entt::registry& registry, const String& name, double duration
) {
  const auto& config = registry.ctx().get<VignetteConfig>();
  // 存在しない名前は、次の Update を待たずにここで失敗させる
  static_cast<void>(config.look(name));
  for (auto&& [entity, vignette] : registry.view<Vignette>().each()) {
    vignette.from = CurrentLook(vignette, config);
    vignette.target = name;
    vignette.duration = duration;
    vignette.elapsed = 0.0;
  }
}

bool VignetteSystem::IsTransitioning(const entt::registry& registry) {
  for (auto&& [entity, vignette] : registry.view<const Vignette>().each()) {
    if (vignette.elapsed < vignette.duration) {
      return true;
    }
  }
  return false;
}
