#include "System/SparkSystem.hpp"

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/Spark.hpp"

void SparkSystem::Spawn(
    entt::registry& registry, const FrameData& frameData,
    const Array<BubblePop>& pops, const SparkConfig& config
) {
  const auto& random = frameData.random;
  for (const auto& pop : pops) {
    // 水面で farScale、下端で 1
    const double scale = Math::Lerp(config.farScale, 1.0, pop.depthRate);

    const auto entity = registry.create();
    registry.emplace<Spark>(
        entity,
        Spark{
            .riseSpeed =
                random.range(config.riseSpeed.min, config.riseSpeed.max) *
                scale,
            .baseX = pop.pos.x,
            .swayAmplitude =
                random
                    .range(config.swayAmplitude.min, config.swayAmplitude.max) *
                scale,
            .swayPeriod =
                random.range(config.swayPeriod.min, config.swayPeriod.max),
            .swayPhase = random.range(0.0, Math::TwoPi),
            .age = 0.0,
            .offscreenMargin = config.offscreenMargin,
        }
    );
    // 泡・波紋より手前の層に置く
    registry.emplace<DrawPos>(
        entity, DrawPos{.pos = pop.pos, .layer = DrawLayer::kBackground + 1}
    );
    registry.emplace<Drawable>(
        entity,
        ShadowedCircleDrawable{
            .radius = config.radius * scale,
            .shadowColor = config.shadowColor,
            .blur = config.blur * scale,
            .spread = config.spread * scale,
        }
    );
    registry.emplace<DrawColor>(entity, DrawColor{.color = config.color});
  }
}

void SparkSystem::Update(entt::registry& registry, double dt) {
  Array<entt::entity> offscreen;
  for (const auto [entity, spark, drawPos] :
       registry.view<Spark, DrawPos>().each()) {
    spark.age += dt;
    drawPos.pos.y -= spark.riseSpeed * dt;
    // 生まれた位置から跳ばずに動き出すよう、出だしの sin の値を引く
    const double angle = Math::TwoPi * spark.age / spark.swayPeriod;
    drawPos.pos.x =
        spark.baseX +
        spark.swayAmplitude *
            (Math::Sin(angle + spark.swayPhase) - Math::Sin(spark.swayPhase));
    if (drawPos.pos.y < -spark.offscreenMargin) {
      offscreen.push_back(entity);
    }
  }
  for (const auto entity : offscreen) {
    registry.destroy(entity);
  }
}
