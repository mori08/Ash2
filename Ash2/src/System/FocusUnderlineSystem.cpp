#include "System/FocusUnderlineSystem.hpp"

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/FocusUnderline.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"

namespace {

/// 厚みから、中心から上下の頂点までの距離への倍率
constexpr double kHalfRatio = 0.5;

/// @brief 左右に尖るひし形の頂点を作る
/// @param halfWidth 中心から左右の頂点までの距離（px）
/// @param halfThickness 中心から上下の頂点までの距離（px）
[[nodiscard]] QuadDrawable MakeUnderlineQuad(
    double halfWidth, double halfThickness
) {
  return QuadDrawable{
      .vertices = {
          Vec2{-halfWidth, 0.0}, Vec2{0.0, -halfThickness},
          Vec2{halfWidth, 0.0}, Vec2{0.0, halfThickness}
      }
  };
}

/// @brief 親が選択中でない下線を破棄する
void DestroyOrphanedUnderlines(entt::registry& registry) {
  // 走査中に destroy しないよう、先に集める
  Array<entt::entity> stale;
  for (const auto entity :
       registry.view<const FocusUnderline, const Hierarchy>()) {
    const entt::entity parent = registry.get<const Hierarchy>(entity).parent();
    if (parent == entt::null || !registry.all_of<Focused>(parent)) {
      stale.push_back(entity);
    }
  }
  for (const entt::entity entity : stale) {
    Hierarchy::DestroyWithChildren(registry, entity);
  }
}

/// @brief button の子として、幅 0 の下線を作る
void CreateUnderline(
    entt::registry& registry, entt::entity button,
    const FocusUnderlineConfig& config
) {
  const auto& buttonPos = registry.get<DrawPos>(button);

  const auto entity = registry.create();
  registry.emplace<FocusUnderline>(
      entity,
      FocusUnderline{
          .elapsed = 0.0,
          .growDuration = config.growDuration,
          .halfWidth = config.halfWidth,
          .halfThickness = config.thickness * kHalfRatio
      }
  );
  // 2D では子の DrawPos が親に追従しないため、作るときに位置を置く
  registry.emplace<DrawPos>(
      entity,
      DrawPos{
          .pos = buttonPos.pos + Vec2{0.0, config.offsetY},
          .layer = DrawLayer::kHud
      }
  );
  registry.emplace<Drawable>(
      entity, MakeUnderlineQuad(0.0, config.thickness * kHalfRatio)
  );
  registry.emplace<DrawColor>(entity, DrawColor{.color = config.color});
  Hierarchy::Attach(registry, button, entity);
}

}  // namespace

void FocusUnderlineSystem::Update(
    entt::registry& registry, double dt, Optional<entt::entity> focusEntered,
    const FocusUnderlineConfig& config
) {
  DestroyOrphanedUnderlines(registry);

  if (focusEntered) {
    CreateUnderline(registry, *focusEntered, config);
  }

  for (const auto [entity, underline, drawable] :
       registry.view<FocusUnderline, Drawable>().each()) {
    underline.elapsed += dt;
    const double progress =
        Min(underline.elapsed / underline.growDuration, 1.0);
    drawable = MakeUnderlineQuad(
        underline.halfWidth * EaseOutCubic(progress), underline.halfThickness
    );
  }
}
