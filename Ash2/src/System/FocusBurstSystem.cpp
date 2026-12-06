#include "System/FocusBurstSystem.hpp"

#include "Component/DrawPos.hpp"
#include "System/BubbleSystem.hpp"

namespace {
/// 泡が左に割れる確率
constexpr double kLeftProbability = 0.5;
}  // namespace

void FocusBurstSystem::Spawn(
    entt::registry& registry, const FrameData& frameData,
    Optional<entt::entity> focusEntered, const FocusBurstConfig& config,
    const BubbleConfig& bubbleConfig, const RectF& area
) {
  if (!focusEntered) return;

  const Vec2 center = registry.get<DrawPos>(*focusEntered).pos;
  for (int32 i = 0; i < config.count; ++i) {
    // 左右はランダムに選ぶ
    const double side =
        (frameData.random.range(0.0, 1.0) < kLeftProbability) ? -1.0 : 1.0;
    const BubbleParam param{
        .popPos =
            Vec2{
                center.x +
                    side * frameData.random
                               .range(config.offsetX.min, config.offsetX.max),
                center.y + frameData.random.range(
                               config.popOffsetYMin, config.popOffsetYMax
                           )
            },
        .rise = frameData.random.range(config.rise.min, config.rise.max),
        .speed = frameData.random.range(config.speed.min, config.speed.max),
        .radius = frameData.random.range(config.radius.min, config.radius.max)
    };
    BubbleSystem::SpawnAt(registry, bubbleConfig, area, param);
  }
}
