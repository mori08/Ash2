#include "System/BubbleSystem.hpp"

#include "Component/Bubble.hpp"
#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"

namespace {

/// @brief 奥行きの倍率（水面 = area の上端で farScale、下端で 1）
[[nodiscard]] double DepthScale(
    const BubbleConfig& config, const RectF& area, double y
) {
  return Math::Lerp(config.farScale, 1.0, (y - area.y) / area.h);
}

}  // namespace

void BubbleSystem::SpawnAt(
    entt::registry& registry, const BubbleConfig& config, const RectF& area,
    const BubbleParam& param
) {
  const Vec2& popPos = param.popPos;
  const double depthRate = (popPos.y - area.y) / area.h;
  const double scale = DepthScale(config, area, popPos.y);
  const double startY = popPos.y + param.rise * scale;

  const auto entity = registry.create();
  registry.emplace<Bubble>(
      entity,
      Bubble{
          .popY = popPos.y,
          .startY = startY,
          .depthRate = depthRate,
          .speed = param.speed * scale,
          .popAlpha = config.popAlpha,
          .birthAlpha = param.birthAlpha
      }
  );
  // 奥の泡から順に描く
  registry.emplace<DrawPos>(
      entity,
      DrawPos{
          .pos = Vec2{popPos.x, startY},
          .layer = DrawLayer::kBackground,
          .depth = -popPos.y
      }
  );
  registry.emplace<Drawable>(
      entity, CircleDrawable{.radius = param.radius * scale}
  );
  registry.emplace<DrawColor>(
      entity, DrawColor{.color = ColorF{config.color, param.birthAlpha}}
  );
}

void BubbleSystem::Spawn(
    entt::registry& registry, const FrameData& frameData,
    const BubbleConfig& config, const RectF& area
) {
  const Vec2 popPos{
      frameData.random.range(area.x, area.x + area.w),
      frameData.random.range(area.y + config.popMargin, area.y + area.h)
  };
  SpawnAt(
      registry, config, area,
      BubbleParam{
          .popPos = popPos,
          .rise = config.rise,
          .speed = config.speed,
          .radius = config.radius
      }
  );
}

double BubbleSystem::RiseBetween(
    const BubbleConfig& config, const RectF& area, double startY, double popY
) {
  return (startY - popY) / DepthScale(config, area, popY);
}

Array<SurfacePoint> BubbleSystem::Update(
    entt::registry& registry, const FrameData& frameData
) {
  Array<entt::entity> popped;
  Array<SurfacePoint> pops;
  for (const auto [entity, bubble, drawPos, drawColor] :
       registry.view<const Bubble, DrawPos, DrawColor>().each()) {
    drawPos.pos.y -= bubble.speed * frameData.dt;
    if (drawPos.pos.y <= bubble.popY) {
      popped.push_back(entity);
      pops.push_back(
          SurfacePoint{
              .pos = Vec2{drawPos.pos.x, bubble.popY},
              .depthRate = bubble.depthRate
          }
      );
      continue;
    }

    // 生まれた位置で 0、割れる位置で 1
    const double progress =
        (bubble.startY - drawPos.pos.y) / (bubble.startY - bubble.popY);
    drawColor.color.a =
        Math::Lerp(bubble.birthAlpha, bubble.popAlpha, progress * progress);
  }
  for (const auto entity : popped) {
    registry.destroy(entity);
  }
  return pops;
}
