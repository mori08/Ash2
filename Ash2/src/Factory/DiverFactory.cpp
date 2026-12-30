#include "Factory/DiverFactory.hpp"

#include "Component/Diver.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/SpriteAnimation.hpp"
#include "System/AnimationSystem.hpp"

namespace {
/// 植物（0.5）と水面線（0.0）より手前、泡（水面より下の y
/// の符号を反転した値）より奥
constexpr double kDiverDepth = -1.0;
}  // namespace

entt::entity DiverFactory::Create(
    entt::registry& registry, const DiveConfig& config
) {
  const auto entity = registry.create();
  registry.emplace<Diver>(entity, Diver{.speed = config.fallSpeed});
  // 下端中央が基準点なので、y = 0 で全身が画面の外になる
  registry.emplace<DrawPos>(
      entity,
      DrawPos{
          .pos = Vec2{config.x, 0.0},
          .layer = DrawLayer::kBackground,
          .depth = kDiverDepth
      }
  );
  registry.emplace<Drawable>(
      entity, TextureDrawable{.anchor = DrawAnchor::BottomCenter}
  );
  registry.emplace<DrawColor>(entity, DrawColor{.color = config.color});
  registry.emplace<SpriteAnimation>(
      entity, SpriteAnimation{.dataKey = U"player", .currentClip = U"downed"}
  );
  // 1コマの絵なので、ここで入れれば以降は更新しなくてよい
  AnimationSystem::Update(registry, 0.0);
  return entity;
}
