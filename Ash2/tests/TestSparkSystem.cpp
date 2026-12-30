#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/Spark.hpp"
#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/SparkSystem.hpp"

namespace {

constexpr int32 kSpawnCount = 200;
const SparkConfig kConfig{
    .color = ColorF{0.9, 0.8, 0.7},
    .shadowColor = ColorF{0.1, 0.2, 0.3},
    .radius = 2.0,
    .blur = 10.0,
    .spread = 4.0,
    .farScale = 0.5,
    .riseSpeed = {.min = 20.0, .max = 40.0},
    .swayAmplitude = {.min = 6.0, .max = 12.0},
    .swayPeriod = {.min = 4.0, .max = 8.0},
    .offscreenMargin = 20.0,
};

/// @brief 同じ奥行きで泡が割れた位置を kSpawnCount 個分、火の粉にする
void SpawnMany(entt::registry& registry, double depthRate) {
  const Array<SurfacePoint> pops(
      kSpawnCount,
      SurfacePoint{.pos = Vec2{50.0, 200.0}, .depthRate = depthRate}
  );
  SparkSystem::Spawn(registry, FrameData{}, pops, kConfig);
}

/// @brief 水面（0）・画面の下端（1）で泡が割れた位置から火の粉を1つ作る
/// @note registry に火の粉がまだ無いときだけ使う（2つ目以降は view
/// から取れない）
entt::entity SpawnAt(entt::registry& registry, double depthRate) {
  SparkSystem::Spawn(
      registry, FrameData{},
      {SurfacePoint{.pos = Vec2{50.0, 200.0}, .depthRate = depthRate}}, kConfig
  );
  return registry.view<Spark>().back();
}

/// @brief MakeSpark で作る火の粉の状態をまとめた構造体
struct SparkSeed {
  /// 現在の y 座標
  double y = 200.0;
};

/// @brief 昇る途中の火の粉を作る（x = 50 で生まれ、毎秒 10 昇り、振れ幅 8、
/// 1往復 4 秒、位相 1.0）
entt::entity MakeSpark(entt::registry& registry, const SparkSeed& seed = {}) {
  const auto entity = registry.create();
  registry.emplace<Spark>(
      entity,
      Spark{
          .riseSpeed = 10.0,
          .baseX = 50.0,
          .swayAmplitude = 8.0,
          .swayPeriod = 4.0,
          .swayPhase = 1.0,
          .age = 0.0,
          .offscreenMargin = 20.0,
      }
  );
  registry.emplace<DrawPos>(entity, DrawPos{.pos = Vec2{50.0, seed.y}});
  return entity;
}

}  // namespace

TEST_CASE("SparkSystem::Spawn - creates one spark per pop") {
  entt::registry registry;
  SparkSystem::Spawn(
      registry, FrameData{},
      {SurfacePoint{.pos = Vec2{10.0, 200.0}, .depthRate = 0.2},
       SurfacePoint{.pos = Vec2{20.0, 300.0}, .depthRate = 0.8}},
      kConfig
  );

  REQUIRE(registry.view<Spark>().size() == 2);
}

TEST_CASE("SparkSystem::Spawn - creates nothing without pops") {
  entt::registry registry;
  SparkSystem::Spawn(registry, FrameData{}, {}, kConfig);

  REQUIRE(registry.view<Spark>().empty());
}

TEST_CASE("SparkSystem::Spawn - starts at the pop position with the colors") {
  entt::registry registry;
  const auto spark = SpawnAt(registry, 1.0);

  REQUIRE(registry.get<DrawPos>(spark).pos == Vec2{50.0, 200.0});
  REQUIRE(registry.get<DrawPos>(spark).layer == DrawLayer::kBackground + 1);
  REQUIRE(registry.get<DrawColor>(spark).color == kConfig.color);
  const auto& drawable =
      std::get<ShadowedCircleDrawable>(registry.get<Drawable>(spark));
  REQUIRE(drawable.shadowColor == kConfig.shadowColor);
  REQUIRE(registry.get<Spark>(spark).baseX == 50.0);
  REQUIRE(registry.get<Spark>(spark).age == 0.0);
  REQUIRE(registry.get<Spark>(spark).offscreenMargin == 20.0);
}

TEST_CASE("SparkSystem::Spawn - near sparks keep the configured size") {
  entt::registry registry;
  const auto spark = SpawnAt(registry, 1.0);

  const auto& drawable =
      std::get<ShadowedCircleDrawable>(registry.get<Drawable>(spark));
  REQUIRE(drawable.radius == Approx(2.0));
  REQUIRE(drawable.blur == Approx(10.0));
  REQUIRE(drawable.spread == Approx(4.0));
}

TEST_CASE("SparkSystem::Spawn - far sparks are smaller by far scale") {
  entt::registry registry;
  const auto spark = SpawnAt(registry, 0.0);

  const auto& drawable =
      std::get<ShadowedCircleDrawable>(registry.get<Drawable>(spark));
  REQUIRE(drawable.radius == Approx(2.0 * 0.5));
  REQUIRE(drawable.blur == Approx(10.0 * 0.5));
  REQUIRE(drawable.spread == Approx(4.0 * 0.5));
}

TEST_CASE("SparkSystem::Spawn - motion values stay inside the ranges") {
  // 奥行き 0.0 の倍率は farScale（0.5）。速さと振れ幅だけが倍率を受ける
  entt::registry registry;
  SpawnMany(registry, 0.0);

  REQUIRE(registry.view<Spark>().size() == kSpawnCount);
  for (const auto [entity, spark] : registry.view<const Spark>().each()) {
    REQUIRE(spark.riseSpeed >= 20.0 * 0.5);
    REQUIRE(spark.riseSpeed <= 40.0 * 0.5);
    REQUIRE(spark.swayAmplitude >= 6.0 * 0.5);
    REQUIRE(spark.swayAmplitude <= 12.0 * 0.5);
    REQUIRE(spark.swayPeriod >= 4.0);
    REQUIRE(spark.swayPeriod <= 8.0);
    REQUIRE(spark.swayPhase >= 0.0);
    REQUIRE(spark.swayPhase <= Math::TwoPi);
  }
}

TEST_CASE("SparkSystem::SpawnSplash - bursts upward inside the ranges") {
  // 奥行き 0.0 の倍率は farScale（0.5）
  entt::registry registry;
  const SparkSplashConfig splash{
      .count = kSpawnCount,
      .speed = {.min = 100.0, .max = 200.0},
      .angle = 45.0,
      .slowdownTime = 0.2,
      .size = {.min = 1.0, .max = 2.0},
  };
  SparkSystem::SpawnSplash(
      registry, FrameData{},
      SurfacePoint{.pos = Vec2{50.0, 200.0}, .depthRate = 0.0}, 30.0, kConfig,
      splash
  );

  REQUIRE(registry.view<SparkBurst>().size() == kSpawnCount);
  for (const auto [entity, burst, spark, drawPos, drawable] :
       registry
           .view<const SparkBurst, const Spark, const DrawPos, const Drawable>()
           .each()) {
    REQUIRE(burst.velocity.length() >= Approx(100.0 * 0.5));
    REQUIRE(burst.velocity.length() <= Approx(200.0 * 0.5));
    // 真上から 45 度以内なら、縦の速さは横の速さ以上になる
    REQUIRE(-burst.velocity.y >= Approx(Abs(burst.velocity.x)));
    REQUIRE(drawPos.pos.x >= 20.0);
    REQUIRE(drawPos.pos.x <= 80.0);
    REQUIRE(drawPos.pos.y == 200.0);
    REQUIRE(spark.baseX == drawPos.pos.x);
    const double radius = std::get<ShadowedCircleDrawable>(drawable).radius;
    REQUIRE(radius >= Approx(2.0 * 0.5));
    REQUIRE(radius <= Approx(2.0 * 0.5 * 2.0));
  }
}

TEST_CASE("SparkSystem::Update - burst fades regardless of the frame rate") {
  const SparkBurst burst{.velocity = Vec2{100.0, -200.0}, .slowdownTime = 0.2};
  entt::registry coarse;
  const auto coarseSpark = MakeSpark(coarse);
  coarse.emplace<SparkBurst>(coarseSpark, burst);
  entt::registry fine;
  const auto fineSpark = MakeSpark(fine);
  fine.emplace<SparkBurst>(fineSpark, burst);

  SparkSystem::Update(coarse, 0.4);
  for (int32 i = 0; i < 4; ++i) {
    SparkSystem::Update(fine, 0.1);
  }

  const Vec2 coarsePos = coarse.get<DrawPos>(coarseSpark).pos;
  const Vec2 finePos = fine.get<DrawPos>(fineSpark).pos;
  REQUIRE(coarsePos.x == Approx(finePos.x));
  REQUIRE(coarsePos.y == Approx(finePos.y));
  // 勢いが無ければ y は 200 - 10 * 0.4 = 196 にとどまる
  REQUIRE(coarsePos.y < 196.0);
  REQUIRE(
      coarse.get<SparkBurst>(coarseSpark).velocity.length() <
      burst.velocity.length()
  );
}

TEST_CASE("SparkSystem::Update - spark rises by speed times dt") {
  entt::registry registry;
  const auto spark = MakeSpark(registry);

  SparkSystem::Update(registry, 0.5);

  REQUIRE(registry.get<DrawPos>(spark).pos.y == Approx(195.0));
  REQUIRE(registry.get<Spark>(spark).age == Approx(0.5));
}

TEST_CASE("SparkSystem::Update - spark sways around its birth x") {
  entt::registry registry;
  const auto spark = MakeSpark(registry);

  SparkSystem::Update(registry, 1.0);

  // 生まれた位置から跳ばないよう、出だしの sin の値を引いた式になる
  const double expected =
      50.0 + 8.0 * (Math::Sin(Math::TwoPi * 1.0 / 4.0 + 1.0) - Math::Sin(1.0));
  REQUIRE(registry.get<DrawPos>(spark).pos.x == Approx(expected));
}

TEST_CASE("SparkSystem::Update - spark starts moving from its birth x") {
  entt::registry registry;
  const auto spark = MakeSpark(registry);

  SparkSystem::Update(registry, 0.0);

  REQUIRE(registry.get<DrawPos>(spark).pos.x == Approx(50.0));
}

TEST_CASE("SparkSystem::Update - spark stays while inside the margin") {
  entt::registry registry;
  const auto spark = MakeSpark(registry, {.y = -15.0});

  // -15 - 4 = -19 は余裕（20）の内側
  SparkSystem::Update(registry, 0.4);

  REQUIRE(registry.valid(spark));
  REQUIRE(registry.get<DrawPos>(spark).pos.y == Approx(-19.0));
}

TEST_CASE("SparkSystem::Update - spark is destroyed past the margin") {
  entt::registry registry;
  const auto spark = MakeSpark(registry, {.y = -15.0});

  // 動かした後の -25 で判定するので、同じ更新で消える
  SparkSystem::Update(registry, 1.0);

  REQUIRE_FALSE(registry.valid(spark));
  REQUIRE(registry.view<Spark>().empty());
}

#endif
