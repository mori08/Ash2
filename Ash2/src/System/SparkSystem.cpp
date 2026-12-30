#include "System/SparkSystem.hpp"

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/Spark.hpp"

namespace {

/// @brief 奥行きの倍率（水面で farScale、画面の下端で 1）
[[nodiscard]] double DepthScale(const SparkConfig& config, double depthRate) {
  return Math::Lerp(config.farScale, 1.0, depthRate);
}

/// @brief 火の粉を1つ作る
/// @param size 奥行きの倍率とは別に、円の大きさへ掛ける倍率
entt::entity CreateSpark(
    entt::registry& registry, const FrameData& frameData,
    const SurfacePoint& at, const SparkConfig& config, double size
) {
  const auto& random = frameData.random;
  const double scale = DepthScale(config, at.depthRate);

  const auto entity = registry.create();
  registry.emplace<Spark>(
      entity,
      Spark{
          .riseSpeed =
              random.range(config.riseSpeed.min, config.riseSpeed.max) * scale,
          .baseX = at.pos.x,
          .swayAmplitude =
              random.range(config.swayAmplitude.min, config.swayAmplitude.max) *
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
      entity, DrawPos{.pos = at.pos, .layer = DrawLayer::kBackground + 1}
  );
  registry.emplace<Drawable>(
      entity,
      ShadowedCircleDrawable{
          .radius = config.radius * scale * size,
          .shadowColor = config.shadowColor,
          .blur = config.blur * scale * size,
          .spread = config.spread * scale * size,
      }
  );
  registry.emplace<DrawColor>(entity, DrawColor{.color = config.color});
  return entity;
}

}  // namespace

void SparkSystem::Spawn(
    entt::registry& registry, const FrameData& frameData,
    const Array<SurfacePoint>& pops, const SparkConfig& config
) {
  for (const auto& pop : pops) {
    CreateSpark(registry, frameData, pop, config, 1.0);
  }
}

void SparkSystem::SpawnSplash(
    entt::registry& registry, const FrameData& frameData,
    const SurfacePoint& center, double halfWidth, const SparkConfig& config,
    const SparkSplashConfig& splash
) {
  const auto& random = frameData.random;
  const double scale = DepthScale(config, center.depthRate);
  const double maxAngle = Math::ToRadians(splash.angle);
  for (int32 i = 0; i < splash.count; ++i) {
    SurfacePoint at = center;
    at.pos.x += random.range(-halfWidth, halfWidth);
    const auto entity = CreateSpark(
        registry, frameData, at, config,
        random.range(splash.size.min, splash.size.max)
    );
    // 真上を 0 とした向き
    const double angle = random.range(-maxAngle, maxAngle);
    const double speed =
        random.range(splash.speed.min, splash.speed.max) * scale;
    registry.emplace<SparkBurst>(
        entity,
        SparkBurst{
            .velocity = Vec2{Math::Sin(angle), -Math::Cos(angle)} * speed,
            .slowdownTime = splash.slowdownTime,
        }
    );
  }
}

void SparkSystem::Update(entt::registry& registry, double dt) {
  for (const auto [entity, burst, spark, drawPos] :
       registry.view<SparkBurst, Spark, DrawPos>().each()) {
    // フレームレートで飛ぶ距離が変わらないよう、指数で減速する速さを積分する
    const double decay = Math::Exp(-dt / burst.slowdownTime);
    const Vec2 move = burst.velocity * burst.slowdownTime * (1.0 - decay);
    spark.baseX += move.x;
    drawPos.pos.y += move.y;
    burst.velocity *= decay;
  }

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
