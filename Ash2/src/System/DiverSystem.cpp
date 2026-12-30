#include "System/DiverSystem.hpp"

#include "Component/Diver.hpp"
#include "Component/DrawPos.hpp"

namespace {

/// @brief 体の周りに、出た瞬間から見える泡を1つ出す
///
/// 泡は水に入った位置の真下を昇り、その水面で割れる。体がまだ水面より上に
/// あるときは、水面のすぐ下から出す。
/// @param bodyBottom 体の下端中央（画面座標、px）
void SpawnBodyBubble(
    entt::registry& registry, const FrameData& frameData,
    const Vec2& bodyBottom, const DiveConfig& dive, const BubbleConfig& bubble,
    const RectF& area
) {
  const double startX =
      bodyBottom.x +
      frameData.random.range(-dive.bodyHalfWidth, dive.bodyHalfWidth);
  const double bodyY =
      bodyBottom.y - frameData.random.range(0.0, dive.bodyHeight);
  const double popY = Clamp(
      dive.entryY + frameData.random.range(-dive.popSpread, dive.popSpread),
      area.y + bubble.popMargin, area.y + area.h
  );
  const double rise =
      Max(frameData.random.range(dive.rise.min, dive.rise.max),
          BubbleSystem::RiseBetween(bubble, area, bodyY, popY));
  BubbleSystem::SpawnAt(
      registry, bubble, area,
      BubbleParam{
          .popPos = Vec2{startX, popY},
          .rise = rise,
          .speed = frameData.random.range(dive.speed.min, dive.speed.max),
          .radius = frameData.random.range(dive.radius.min, dive.radius.max),
          .birthAlpha = bubble.popAlpha
      }
  );
}

}  // namespace

Array<SurfacePoint> DiverSystem::Update(
    entt::registry& registry, const FrameData& frameData,
    const DiveConfig& dive, const BubbleConfig& bubble, const RectF& area
) {
  // このフレームに水に入ったものを同じフレームで沈ませないよう、先に処理する
  for (const auto [entity, diver, drawPos, submerged] :
       registry.view<Diver, DrawPos, Submerged>().each()) {
    // フレームレートで沈む距離が変わらないよう、指数で減速する速さを積分する
    const double decay = Math::Exp(-frameData.dt / dive.slowdownTime);
    const double excess = diver.speed - dive.sinkSpeed;
    drawPos.pos.y +=
        dive.sinkSpeed * frameData.dt +
        excess * dive.slowdownTime * (1.0 - decay);
    diver.speed = dive.sinkSpeed + excess * decay;

    submerged.bubbleWait -= frameData.dt;
    while (submerged.bubbleWait <= 0.0) {
      submerged.bubbleWait += dive.trailInterval;
      SpawnBodyBubble(registry, frameData, drawPos.pos, dive, bubble, area);
    }
  }

  Array<entt::entity> entered;
  Array<SurfacePoint> entries;
  for (const auto [entity, diver, drawPos] :
       registry.view<const Diver, DrawPos>(entt::exclude<Submerged>).each()) {
    drawPos.pos.y += diver.speed * frameData.dt;
    if (drawPos.pos.y < dive.entryY) continue;
    entered.push_back(entity);
    entries.push_back(
        SurfacePoint{
            .pos = Vec2{drawPos.pos.x, dive.entryY},
            .depthRate = (dive.entryY - area.y) / area.h
        }
    );
    for (int32 i = 0; i < dive.splashCount; ++i) {
      SpawnBodyBubble(registry, frameData, drawPos.pos, dive, bubble, area);
    }
  }
  for (const auto entity : entered) {
    registry.emplace<Submerged>(
        entity, Submerged{.bubbleWait = dive.trailInterval}
    );
  }
  return entries;
}
