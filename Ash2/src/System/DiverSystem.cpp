#include "System/DiverSystem.hpp"

#include "Component/Diver.hpp"
#include "Component/DrawPos.hpp"
#include "System/BubbleSystem.hpp"

namespace {

/// @brief 体の周りに、出た瞬間から見える泡を1つ出す
/// @param bodyBottom 体の下端中央（画面座標、px）
void SpawnBodyBubble(
    entt::registry& registry, const FrameData& frameData,
    const Vec2& bodyBottom, const DiveConfig& dive, const BubbleConfig& bubble,
    const RectF& area
) {
  const double startX =
      bodyBottom.x +
      frameData.random.range(-dive.bodyHalfWidth, dive.bodyHalfWidth);
  const double startY =
      bodyBottom.y - frameData.random.range(0.0, dive.bodyHeight);
  const double rise = frameData.random.range(dive.rise.min, dive.rise.max);
  // 昇る距離しだいで沼の外に出るため、割れる位置を沼の範囲に収める
  const double popY = Clamp(
      BubbleSystem::PopY(bubble, area, startY, rise), area.y + bubble.popMargin,
      area.y + area.h
  );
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

void DiverSystem::Update(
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
  for (const auto [entity, diver, drawPos] :
       registry.view<const Diver, DrawPos>(entt::exclude<Submerged>).each()) {
    drawPos.pos.y += diver.speed * frameData.dt;
    if (drawPos.pos.y < dive.entryY) continue;
    entered.push_back(entity);
    for (int32 i = 0; i < dive.splashCount; ++i) {
      SpawnBodyBubble(registry, frameData, drawPos.pos, dive, bubble, area);
    }
  }
  for (const auto entity : entered) {
    registry.emplace<Submerged>(
        entity, Submerged{.bubbleWait = dive.trailInterval}
    );
  }
}
