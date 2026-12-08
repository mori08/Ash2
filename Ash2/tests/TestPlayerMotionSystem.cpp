#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Component/Attack.hpp"
#include "Component/AttackOrb.hpp"
#include "Component/Collider.hpp"
#include "Component/Drawable.hpp"
#include "Component/FadeOut.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Hitstop.hpp"
#include "Component/Hp.hpp"
#include "Component/Invincible.hpp"
#include "Component/LocalOffset.hpp"
#include "Component/LockOn.hpp"
#include "Component/Player.hpp"
#include "Component/PlayerMotion.hpp"
#include "Component/Projectile.hpp"
#include "Component/SpriteAnimation.hpp"
#include "Component/Stamina.hpp"
#include "Component/Team.hpp"
#include "Component/Velocity.hpp"
#include "Component/WorldPos.hpp"
#include "Config/AnimationData.hpp"
#include "Config/PlayerConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/AttachmentSystem.hpp"
#include "System/HierarchySystem.hpp"
#include "System/HitSystem.hpp"
#include "System/MotionSystem.hpp"
#include "System/PlayerMotionSystem.hpp"

namespace {

/// @brief テスト用の registry.ctx() セットアップ（PlayerConfig +
/// AnimationDataRegistry）
void SetupContext(entt::registry& registry) {
  // 本番（InitializeRegistry）と同じく Hierarchy の破棄シグナルを登録する
  HierarchySystem::Connect(registry);
  registry.ctx().emplace<PlayerConfig>(PlayerConfig{
      .speed = 100.0,
      .jumpSpeed = 300.0,
      .gravity = 800.0,
      .capsuleRadius = 20.0,
      .capsuleHeight = 60.0,
      .melee =
          {
              .capMidH = 40.0,
              .reach = 50.0,
              .damage = 10,
              .chain =
                  {
                      // 1段目相当（突き出し）
                      MeleeSwingConfig{
                          .timeline =
                              {.windupSec = 0.05,
                               .activeSec = 0.10,
                               .recoveryASec = 0.0,
                               .recoveryBSec = 0.20},
                          .radius = 20.0,
                          .trajectory = MeleeTrajectory::Thrust,
                          .hitstopSec = 0.05,
                          .reaction = ReactionLevel::Stagger,
                          .staminaCost = 2,
                      },
                      // 2段目相当（斬り上げ）
                      MeleeSwingConfig{
                          .timeline =
                              {.windupSec = 0.05,
                               .activeSec = 0.15,
                               .recoveryASec = 0.0,
                               .recoveryBSec = 0.20},
                          .radius = 20.0,
                          .trajectory = MeleeTrajectory::Slash,
                          .slashRiseHeight = 40.0,
                          .hitstopSec = 0.05,
                          .reaction = ReactionLevel::Stagger,
                          .staminaCost = 3,
                      },
                  },
              .finisher =
                  {
                      // 締め段相当（突き出し、光2つ）
                      .swing =
                          MeleeSwingConfig{
                              .timeline =
                                  {.windupSec = 0.10,
                                   .activeSec = 0.20,
                                   .recoveryASec = 0.0,
                                   .recoveryBSec = 0.20},
                              .radius = 25.0,
                              .trajectory = MeleeTrajectory::Thrust,
                              .hitstopSec = 0.13,
                              .reaction = ReactionLevel::Blow,
                              .staminaCost = 5,
                          },
                      .lightGap = 36.0,
                  },
          },
      .ranged =
          {.reach = 100.0,
           .radius = 5.0,
           .damage = 5,
           .bulletSpeed = 300.0,
           .spawnHeight = 40.0,
           .recoverySec = 0.15},
      .dash =
          {.speed = 500.0,
           .timeline =
               {.windupSec = 0.0,
                .activeSec = 0.15,
                .recoveryASec = 0.15,
                .recoveryBSec = 0.15},
           .staminaCost = 20},
      .dashAttack =
          {.timeline =
               {.windupSec = 0.05,
                .activeSec = 0.20,
                .recoveryASec = 0.20,
                .recoveryBSec = 0.0},
           .speed = 600.0,
           .orbitRadius = 30.0,
           .radius = 20.0,
           .damage = 20,
           .hitstopSec = 0.08,
           .reaction = ReactionLevel::Repel,
           .staminaCost = 12},
      .airAttack =
          {.timeline =
               {.windupSec = 0.05,
                .activeSec = 0.25,
                .recoveryASec = 0.20,
                .recoveryBSec = 0.0},
           .driftRatio = 0.5,
           .orbitRadius = 50.0,
           .orbitStartDeg = -120.0,
           .orbitEndDeg = 180.0,
           .radius = 20.0,
           .damage = 15,
           .hitstopSec = 0.08,
           .reaction = ReactionLevel::Repel,
           .staminaCost = 12},
      .stamina = {.max = 100},
      .landing = {.recoverySec = 0.20},
      .attackEffect = {.fadeSec = 0.30},
      .damage = {
          .staggerSec = 0.20,
          .knockbackSpeedW = 250.0,
          .knockbackSpeedH = 300.0,
          .downSec = 0.50,
          .getUpSec = 0.30
      },
  });

  AnimationDataRegistry animReg;
  AnimationData playerData{
      .textureKey = U"player",
      .size = {32, 32},
      .drawOffset = {0, 0},
  };
  playerData.clips[U"idle"] = AnimationClip{.row = 0, .count = 4, .speed = 4.0};
  playerData.clips[U"move"] = AnimationClip{.row = 1, .count = 4, .speed = 8.0};
  playerData.clips[U"jump_rise"] =
      AnimationClip{.row = 2, .count = 1, .speed = 1.0};
  playerData.clips[U"jump_fall"] =
      AnimationClip{.row = 3, .count = 1, .speed = 1.0};
  playerData.clips[U"melee_1"] =
      AnimationClip{.row = 3, .count = 6, .speed = 12.0};
  playerData.clips[U"ranged_attack"] =
      AnimationClip{.row = 4, .count = 4, .speed = 8.0};
  animReg[U"player"] = playerData;
  registry.ctx().emplace<AnimationDataRegistry>(std::move(animReg));
}

/// @brief テスト用のプレイヤーエンティティを生成する（地上・Neutral 付き）
entt::entity MakePlayer(entt::registry& registry) {
  const auto player = registry.create();
  registry.emplace<Player>(player);
  registry.emplace<Team>(player, Team::Player);
  registry.emplace<WorldPos>(player, WorldPos{.w = 0.0, .h = 0.0, .d = 0.0});
  registry.emplace<Velocity>(player);
  registry.emplace<SpriteAnimation>(
      player, SpriteAnimation{.dataKey = U"player", .currentClip = U"idle"}
  );
  registry.emplace<PlayerMotion::Variant>(player, PlayerMotion::Neutral{});
  registry.emplace<Stamina>(player, Stamina{.max = 100, .current = 100});
  registry.emplace<LockOn>(player);
  return player;
}

/// @brief 所有者の子から `Tag` を持つ最初のエンティティを返す
/// @return 見つからなければ entt::null
template <typename Tag>
entt::entity FindChildOrb(entt::registry& registry, entt::entity owner) {
  const auto children = Hierarchy::Children(registry, owner);
  const auto it = std::ranges::find_if(children, [&](entt::entity child) {
    return registry.all_of<Tag>(child);
  });
  return (it != std::default_sentinel) ? *it : entt::null;
}

/// @brief 所有者の子から `Tag` を持つエンティティをすべて収集する
template <typename Tag>
Array<entt::entity>
CollectChildOrbs(entt::registry& registry, entt::entity owner) {
  return Hierarchy::Children(registry, owner) |
         std::views::filter([&](entt::entity child) {
           return registry.all_of<Tag>(child);
         }) |
         std::ranges::to<Array<entt::entity>>();
}

/// @brief 所有者の子から `AttackLightOrb::index` が一致するエンティティを返す
/// @return 見つからなければ entt::null
entt::entity FindLightOrbByIndex(
    entt::registry& registry, entt::entity owner, int32 index
) {
  for (const auto light : CollectChildOrbs<AttackLightOrb>(registry, owner)) {
    if (registry.get<AttackLightOrb>(light).index == index) {
      return light;
    }
  }
  return entt::null;
}

/// @brief ダミーの判定珠を生成し、所有者へアタッチしてタグを付与する
entt::entity MakeDummyHitboxOrb(entt::registry& registry, entt::entity owner) {
  const auto hitbox = registry.create();
  registry.emplace<LocalOffset>(hitbox);
  registry.emplace<Collider>(hitbox);
  registry.emplace<AttackOrb>(hitbox);
  registry.emplace<AttackHitboxOrb>(hitbox);
  Hierarchy::Attach(registry, owner, hitbox);
  return hitbox;
}

}  // namespace

TEST_CASE(
    "PlayerMotionSystem - melee attack input transitions Neutral to "
    "MeleeChain stage 0"
) {
  // 近接攻撃入力で Neutral から MeleeChain（1段目）へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.attackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));

  const auto& chain = std::get<PlayerMotion::MeleeChain>(motion);
  REQUIRE(chain.stage == 0);
  REQUIRE(chain.elapsed == Approx(0.0));
  // 構え中（windupSec 未満）はヒットボックス未生成
  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );
  REQUIRE_FALSE(chain.comboQueued);

  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"melee_1");
  // chain[0].staminaCost(2) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 98);
}

TEST_CASE(
    "PlayerMotionSystem - melee attack input is ignored when stamina is "
    "insufficient"
) {
  // ST不足の場合は近接攻撃入力を無視し Neutral のまま、ST も減らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Stamina>(player).current = 1;  // chain[0].staminaCost(2) 未満

  FrameData frameData{};
  frameData.input.attackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 1);
}

TEST_CASE(
    "PlayerMotionSystem - ranged attack input transitions Neutral to "
    "Ranged"
) {
  // 遠距離攻撃入力で Neutral から Ranged へ遷移し、弾エンティティが生成される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.rangedAttackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Ranged>(motion));

  const auto& ranged = std::get<PlayerMotion::Ranged>(motion);
  REQUIRE(ranged.timer == Approx(0.15));

  REQUIRE(
      registry.get<SpriteAnimation>(player).currentClip == U"ranged_attack"
  );

  // 弾エンティティが生成されている
  const auto bulletView = registry.view<Projectile>();
  REQUIRE(bulletView.size() == 1);
  // 弾に Team::Player が付与されている
  REQUIRE(registry.get<Team>(bulletView.front()) == Team::Player);
}

TEST_CASE("PlayerMotionSystem - ranged attack without lock fires straight") {
  // ロック対象がなければ、弾は正面（facingRight）へ水平に飛ぶ
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.rangedAttackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto bulletView = registry.view<Projectile>();
  REQUIRE(bulletView.size() == 1);
  const auto& vel = registry.get<Velocity>(bulletView.front());
  // facingRight の既定は false（左向き）
  REQUIRE(vel.w == Approx(-300.0));
  REQUIRE(vel.h == Approx(0.0));
  REQUIRE(vel.d == Approx(0.0));
  REQUIRE_FALSE(registry.get<SpriteAnimation>(player).facingRight);
}

TEST_CASE("PlayerMotionSystem - ranged attack aims at the lock target") {
  // ロック対象があれば、弾は狙点（Collider 線分の中点）へ向かって飛ぶ
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // 発射点は WorldPos.h + spawnHeight = (0, 40, 0)。
  // 狙点を (30, 40, 40) に置き、方向を (0.6, 0, 0.8) にする
  const auto target = registry.create();
  registry.emplace<WorldPos>(target, WorldPos{.w = 30.0, .h = 40.0, .d = 40.0});
  registry.emplace<Collider>(
      target,
      Collider{
          .segmentStart = Vec3{0.0, 0.0, 0.0},
          .segmentEnd = Vec3{0.0, 0.0, 0.0},
          .radius = 10.0,
      }
  );
  registry.get<LockOn>(player).target = target;

  FrameData frameData{};
  frameData.input.rangedAttackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto bulletView = registry.view<Projectile>();
  REQUIRE(bulletView.size() == 1);
  const auto& vel = registry.get<Velocity>(bulletView.front());
  REQUIRE(vel.w == Approx(180.0));
  REQUIRE(vel.h == Approx(0.0));
  REQUIRE(vel.d == Approx(240.0));
}

TEST_CASE("PlayerMotionSystem - ranged attack turns to face the lock target") {
  // 標的が背後にいるとき、プレイヤーは振り向いてから撃つ
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<SpriteAnimation>(player).facingRight = true;

  const auto target = registry.create();
  registry.emplace<WorldPos>(
      target, WorldPos{.w = -100.0, .h = 40.0, .d = 0.0}
  );
  registry.emplace<Collider>(
      target,
      Collider{
          .segmentStart = Vec3{0.0, 0.0, 0.0},
          .segmentEnd = Vec3{0.0, 0.0, 0.0},
          .radius = 10.0,
      }
  );
  registry.get<LockOn>(player).target = target;

  FrameData frameData{};
  frameData.input.rangedAttackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto bulletView = registry.view<Projectile>();
  REQUIRE(bulletView.size() == 1);
  REQUIRE(registry.get<Velocity>(bulletView.front()).w == Approx(-300.0));
  REQUIRE_FALSE(registry.get<SpriteAnimation>(player).facingRight);
}

TEST_CASE("PlayerMotionSystem - melee hitbox does not hit its owner") {
  // 近接のヒットボックスは体と重なる位置に生成されるが、同陣営のため
  // 自分には当たらない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto& cfg = registry.ctx().get<PlayerConfig>();
  registry.emplace<Collider>(
      player,
      Collider{
          .segmentStart = Vec3{0.0, 0.0, 0.0},
          .segmentEnd = Vec3{0.0, cfg.capsuleHeight, 0.0},
          .radius = cfg.capsuleRadius
      }
  );
  registry.emplace<Hp>(player, Hp{.max = 100, .current = 100});

  FrameData frameData{};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  // 構え（windupSec）を越えさせてヒットボックスを生成する
  frameData.input.attackDown = false;
  frameData.dt = 0.06;
  MotionSystem::Update(registry, frameData);

  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});

  AttachmentSystem::UpdateTransform(registry);

  REQUIRE(HitSystem::Update(registry).isEmpty());
  REQUIRE(registry.get<Hp>(player).current == 100);

  // 別陣営にすると当たる。上のヒットなしが位置のすれ違いではなく
  // 同陣営スキップによるものだと示す
  registry.replace<Team>(hitbox, Team::Enemy);
  REQUIRE(HitSystem::Update(registry).size() == 1);
  REQUIRE(registry.get<Hp>(player).current < 100);
}

TEST_CASE(
    "PlayerMotionSystem - Neutral move input sets velocity, facing and the "
    "move clip"
) {
  // 移動速度は moveAxis * speed(100.0)。向きは横方向の入力に従う
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.moveAxis = Vec2{0.6, 0.8};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(60.0));
  REQUIRE(vel.d == Approx(80.0));
  REQUIRE(registry.get<SpriteAnimation>(player).facingRight);
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"move");

  frameData.input.moveAxis = Vec2{-1.0, 0.0};
  MotionSystem::Update(registry, frameData);

  REQUIRE_FALSE(registry.get<SpriteAnimation>(player).facingRight);
}

TEST_CASE(
    "PlayerMotionSystem - Neutral without move input stops and keeps facing"
) {
  // 入力がなければ止まって idle になり、向きは直前のまま
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Velocity>(player).w = 100.0;
  auto& anim = registry.get<SpriteAnimation>(player);
  anim.facingRight = true;
  anim.currentClip = U"move";

  MotionSystem::Update(registry, FrameData{});

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(0.0));
  REQUIRE(vel.d == Approx(0.0));
  REQUIRE(registry.get<SpriteAnimation>(player).facingRight);
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"idle");
}

TEST_CASE("PlayerMotionSystem - Neutral while falling plays jump_fall") {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;
  registry.get<Velocity>(player).h = -10.0;

  MotionSystem::Update(registry, FrameData{});

  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"jump_fall");
}

TEST_CASE(
    "PlayerMotionSystem - Landing stops horizontal movement and returns to "
    "Neutral on expiry"
) {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Velocity>(player).w = 100.0;
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Landing{.timer = 0.20}
  );

  // 硬直中は移動入力があっても横移動しない
  FrameData frameData{.dt = 0.15};
  frameData.input.moveAxis = Vec2{1.0, 0.0};
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Landing>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
  REQUIRE(registry.get<Velocity>(player).w == Approx(0.0));
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"landing");

  MotionSystem::Update(registry, FrameData{.dt = 0.15});

  REQUIRE(
      std::holds_alternative<PlayerMotion::Neutral>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE("PlayerMotionSystem - no attack input keeps Neutral") {
  // 攻撃入力がない場合は Neutral のまま
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const FrameData frameData{};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - airborne player attack input transitions Neutral "
    "to AirAttack"
) {
  // 空中にいる場合は攻撃入力で AirAttack へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;

  FrameData frameData{};
  frameData.input.attackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::AirAttack>(motion));

  const auto& air = std::get<PlayerMotion::AirAttack>(motion);
  REQUIRE(air.elapsed == Approx(0.0));
  // 構え中（windupSec 未満）はヒットボックス未生成
  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );

  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"air_attack");
  // airAttack.staminaCost(12) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 88);
}

TEST_CASE(
    "PlayerMotionSystem - air attack input is ignored when stamina is "
    "insufficient"
) {
  // ST不足の場合は空中攻撃入力を無視し Neutral のまま、ST も減らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;
  registry.get<Stamina>(player).current = 11;  // airAttack.staminaCost(12) 未満

  FrameData frameData{};
  frameData.input.attackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 11);
}

TEST_CASE(
    "PlayerMotionSystem - airborne player ranged attack input transitions "
    "Neutral to Ranged"
) {
  // 空中にいる場合も遠距離攻撃入力で Ranged
  // へ遷移し、弾エンティティが生成される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;

  FrameData frameData{};
  frameData.input.rangedAttackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Ranged>(motion));

  const auto& ranged = std::get<PlayerMotion::Ranged>(motion);
  REQUIRE(ranged.timer == Approx(0.15));

  REQUIRE(
      registry.get<SpriteAnimation>(player).currentClip == U"ranged_attack"
  );

  // 弾エンティティが生成されている
  const auto bulletView = registry.view<Projectile>();
  REQUIRE(bulletView.size() == 1);
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack spawns hitbox and moves along vertical "
    "orbit during active frame"
) {
  // 攻撃判定区間でヒットボックスが生成され、w-h 平面上の円軌道で移動する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.0}
  );

  // windupSec(0.05) を跨ぎ、activeSec(0.25) 中の進行度 0.70 地点まで進める
  const FrameData frameData{.dt = 0.225};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::AirAttack>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.valid(hitbox));
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));

  // 進行度0.70 → 角度90°＝真下
  // （w=0、h=capMidH(40.0)-orbitRadius(50.0)=-10.0）
  const auto& localOffset = registry.get<LocalOffset>(hitbox);
  REQUIRE(localOffset.w == Approx(0.0).margin(0.001));
  REQUIRE(localOffset.h == Approx(-10.0));
  REQUIRE(localOffset.d == Approx(0.0));

  const auto& attack = registry.get<Attack>(hitbox);
  REQUIRE(attack.damage == 15);
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack orbit mirrors horizontally when facing "
    "left"
) {
  // 左向きのとき w 成分の符号が反転する（真上・真下では cos=0 で符号の
  // 影響を受けないため、角度0°＝正面になる progress 0.40 で検証する）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）
  registry.get<SpriteAnimation>(player).facingRight = false;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.0}
  );

  // 進行度 0.40（角度0°＝正面）まで進め、w = -orbitRadius にする
  const FrameData frameData{.dt = 0.15};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::AirAttack>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});

  // 進行度0.40 → 角度0°＝正面。w = -orbitRadius(50.0)、h = capMidH(40.0)
  const auto& localOffset = registry.get<LocalOffset>(hitbox);
  REQUIRE(localOffset.w == Approx(-50.0));
  REQUIRE(localOffset.h == Approx(40.0));
  REQUIRE(localOffset.d == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack transitions to Landing when player "
    "lands, destroying leftover hitbox"
) {
  // 後隙中でも接地したら Landing へ強制遷移し、ヒットボックスは破棄される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 0.0;  // 接地

  const auto hitbox = registry.create();
  registry.emplace<LocalOffset>(hitbox);
  registry.emplace<Collider>(hitbox);
  registry.emplace<AttackOrb>(hitbox);
  registry.emplace<AttackHitboxOrb>(hitbox);
  Hierarchy::Attach(registry, player, hitbox);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.1}
  );

  FrameData frameData{.dt = 0.01};
  // 接地フレームは移動入力があってもドリフトさせず速度を 0 に戻す
  frameData.input.moveAxis = Vec2{1.0, 1.0};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Landing>(motion));
  // ヒットボックスは即座に破棄せず、Attack/Collider を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE_FALSE(registry.all_of<Collider>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
  REQUIRE_FALSE(registry.all_of<LocalOffset>(hitbox));

  const auto& landing = std::get<PlayerMotion::Landing>(motion);
  REQUIRE(landing.timer == Approx(0.20));

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(0.0));
  REQUIRE(vel.d == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack transitions to Neutral on recovery "
    "timeout while still airborne"
) {
  // 接地せずに後隙が満了した場合はタイマー満了で Neutral へ戻る
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 500.0;  // 十分な高さで着地しない

  // recoveryBEnd は windupSec+activeSec+recoveryASec+recoveryBSec(0)
  // = 0.05+0.25+0.20 = 0.50
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.49}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack drifts horizontally with move input "
    "during windup"
) {
  // 構え中も移動入力に応じてドリフトする（driftSpeed = speed(100.0) *
  // driftRatio(0.5) = 50.0）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.01};  // windupSec(0.05) 未満に留まる
  frameData.input.moveAxis = Vec2{1.0, -0.5};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(50.0));
  REQUIRE(vel.d == Approx(-25.0));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack drifts horizontally with move input "
    "during active frame"
) {
  // 攻撃判定発生中も移動入力に応じてドリフトする
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）

  // activeStart(0.05) を超え activeEnd(0.30) 未満
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.10}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.moveAxis = Vec2{1.0, -0.5};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(50.0));
  REQUIRE(vel.d == Approx(-25.0));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack drifts horizontally with move input "
    "during recovery"
) {
  // 後隙中も移動入力に応じてドリフトする（recoveryBSec=0 のため
  // activeEnd(0.30) 以降 recoveryBEnd(0.50) までが後隙A）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.35}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.moveAxis = Vec2{1.0, -0.5};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(50.0));
  REQUIRE(vel.d == Approx(-25.0));
}

TEST_CASE(
    "PlayerMotionSystem - AirAttack drift does not change facing direction"
) {
  // ドリフト中に facingRight を更新すると珠の軌道が左右へ飛ぶため、
  // 移動入力の向きにかかわらず facingRight は変わらない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）
  registry.get<SpriteAnimation>(player).facingRight = false;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::AirAttack{.elapsed = 0.10}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.moveAxis = Vec2{1.0, 0.0};  // 右入力（左向きと逆方向）
  MotionSystem::Update(registry, frameData);

  REQUIRE_FALSE(registry.get<SpriteAnimation>(player).facingRight);
}

TEST_CASE(
    "PlayerMotionSystem - jump input immediately switches to jump_rise "
    "clip"
) {
  // ジャンプ入力と同フレームで jump_rise
  // クリップに切り替わる（1フレーム遅延の修正）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.jumpDown = true;

  MotionSystem::Update(registry, frameData);

  REQUIRE(registry.get<Velocity>(player).h == Approx(300.0));
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"jump_rise");
}

TEST_CASE(
    "PlayerMotionSystem - simultaneous jump and melee attack input "
    "transitions to MeleeChain without vertical velocity"
) {
  // 同一フレームのジャンプ＋近接攻撃入力は MeleeChain へ遷移し、上昇しない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.jumpDown = true;
  frameData.input.attackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(registry.get<Velocity>(player).h == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - simultaneous jump and ranged attack input "
    "transitions to Ranged without vertical velocity"
) {
  // 同一フレームのジャンプ＋遠距離攻撃入力は Ranged へ遷移し、上昇しない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.jumpDown = true;
  frameData.input.rangedAttackDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Ranged>(motion));
  REQUIRE(registry.get<Velocity>(player).h == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - simultaneous jump and dash input transitions to "
    "Dash without vertical velocity"
) {
  // 同一フレームのジャンプ＋ダッシュ入力は Dash へ遷移し、上昇しない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.jumpDown = true;
  frameData.input.dashDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  REQUIRE(registry.get<Velocity>(player).h == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - elapsed expiry transitions MeleeChain to Neutral"
) {
  // elapsed が windupSec+activeSec+recoveryBSec を超え、comboQueued
  // が立っていない場合は MeleeChain から Neutral
  // へ遷移し、ヒットボックスが残っていれば解放する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.34}
  );

  const FrameData frameData{.dt = 0.5};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
}

TEST_CASE("PlayerMotionSystem - timer expiry transitions Ranged to Neutral") {
  // timer <= 0 になったら Ranged から Neutral へ遷移する（hitbox を持たない）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Ranged{.timer = 0.1}
  );

  const FrameData frameData{.dt = 0.5};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 elapsed increases but stays "
    "in MeleeChain"
) {
  // recoveryEnd 未満の間は MeleeChain のまま、elapsed が加算される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );

  const FrameData frameData{.dt = 0.1};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).elapsed == Approx(0.1));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 spawns hitbox when entering "
    "active frame"
) {
  // 構え時間（windupSec）を超えた瞬間にヒットボックス（不可視）が生成される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );

  // windupSec(0.05) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.valid(hitbox));
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));

  const auto& attack = registry.get<Attack>(hitbox);
  REQUIRE(attack.hitstopSec > 0.0);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 destroys hitbox when entering "
    "recovery"
) {
  // 攻撃判定終了（windupSec+activeSec）を過ぎたらヒットボックスが解放される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.10}
  );

  // windupSec+activeSec(0.15) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
}

TEST_CASE("PlayerMotionSystem - MeleeChain stage 0 stops horizontal movement") {
  // MeleeChain 中は移動入力があっても横移動が止まる
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.1};
  frameData.input.moveAxis = Vec2{1.0, 0.0};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(0.0));
  REQUIRE(vel.d == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 attack input during windup "
    "fires the next stage once recovery B begins"
) {
  // windup中（elapsed < activeStart）の攻撃入力では即時遷移せず、
  // 入力のないフレームを挟んでも予約が残り、後隙Bに入ってから次段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);
  MotionSystem::Update(registry, FrameData{.dt = 0.01});

  {
    const auto& motion = registry.get<PlayerMotion::Variant>(player);
    REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
    REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 0);
  }

  // 入力なしで後隙B（activeEnd 0.15 以降）まで進める
  MotionSystem::Update(registry, FrameData{.dt = 0.14});

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 attack input during active "
    "fires the next stage once recovery B begins"
) {
  // active中（activeStart <= elapsed < activeEnd）の攻撃入力でも即時遷移せず、
  // 後隙Bに入ってから次段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // windupSec(0.05) を超え activeEnd(0.15) 未満
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.10}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  {
    const auto& motion = registry.get<PlayerMotion::Variant>(player);
    REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
    REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 0);
  }

  // 入力なしで後隙B（activeEnd 0.15 以降）まで進める
  MotionSystem::Update(registry, FrameData{.dt = 0.05});

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 transitions to stage 1 "
    "immediately when comboQueued at activeEnd"
) {
  // activeEnd 到達時に comboQueued が立っていれば即座に次段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd は windupSec+activeSec = 0.15
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.14, .comboQueued = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
  // chain[1].staminaCost(3) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 97);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 stays in MeleeChain and does "
    "not consume stamina when comboQueued but stamina is insufficient for "
    "the next stage"
) {
  // 次段のST不足時は遷移せず MeleeChain（1段目）のまま、ST も減らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Stamina>(player).current = 2;  // chain[1].staminaCost(3) 未満

  // activeEnd は windupSec+activeSec = 0.15
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.14, .comboQueued = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 0);
  REQUIRE(registry.get<Stamina>(player).current == 2);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 transitions to stage 1 "
    "immediately on new attack input during recovery"
) {
  // recovery中（elapsed >= activeEnd）の新規攻撃入力で即座に次段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.15) を既に過ぎている状態（comboQueued は未予約）
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.16}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 attack input during recoveryA "
    "only sets comboQueued and fires after entering recoveryB"
) {
  // 後隙A中（activeEnd <= elapsed < recoveryAEnd）の攻撃入力では即時遷移せず
  // 予約のみ行い、後隙Bに入ってから次段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // 1段目に後隙Aを設定する（activeEnd=0.15、recoveryAEnd=0.25）
  registry.ctx().get<PlayerConfig>().melee.chain[0].timeline.recoveryASec =
      0.10;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.16}
  );

  // 後隙A中の攻撃入力：予約のみで遷移しない
  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  {
    const auto& motion = registry.get<PlayerMotion::Variant>(player);
    REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
    REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 0);
    REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).comboQueued);
  }

  // 後隙Bへ入るまで進める（elapsed 0.17 → 0.27）：予約が発動して次段へ
  const FrameData advance{.dt = 0.10};
  MotionSystem::Update(registry, advance);

  {
    const auto& motion = registry.get<PlayerMotion::Variant>(player);
    REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
    REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
  }
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 transitions to Neutral when "
    "recoveryEnd exceeded without comboQueued"
) {
  // comboQueued が立っていない状態で recoveryEnd を超えたら Neutral へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // recoveryEnd は windupSec+activeSec+recoveryBSec = 0.35
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.34}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 elapsed increases but stays "
    "in MeleeChain"
) {
  // recoveryEnd 未満の間は MeleeChain のまま、elapsed が加算される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.0}
  );

  const FrameData frameData{.dt = 0.1};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).elapsed == Approx(0.1));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 spawns hitbox when entering "
    "active frame"
) {
  // 構え時間（windupSec）を超えた瞬間にヒットボックス（不可視）が生成される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.0}
  );

  // windupSec(0.05) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.valid(hitbox));
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 destroys hitbox when entering "
    "recovery"
) {
  // 攻撃判定終了（windupSec+activeSec）を過ぎたらヒットボックスが解放される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.15}
  );

  // windupSec+activeSec(0.20) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 attack input during windup "
    "fires MeleeFinisher once recovery B begins"
) {
  // windup中（elapsed < activeStart）の攻撃入力では即時遷移せず、
  // 後隙Bに入ってから締め段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::MeleeChain>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );

  // 入力なしで後隙B（activeEnd 0.20 以降）まで進める
  MotionSystem::Update(registry, FrameData{.dt = 0.20});

  REQUIRE(
      std::holds_alternative<PlayerMotion::MeleeFinisher>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 transitions to MeleeFinisher "
    "immediately when comboQueued at activeEnd"
) {
  // activeEnd 到達時に comboQueued が立っていれば即座に締め段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd は windupSec+activeSec = 0.20
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.19, .comboQueued = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"melee_finish");
  // finisher.swing.staminaCost(5) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 95);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 stays in MeleeChain and does "
    "not consume stamina when comboQueued but stamina is insufficient for "
    "MeleeFinisher"
) {
  // 締め段のST不足時は遷移せず MeleeChain のまま、ST も減らない
  // （満了で Neutral へ戻ることでコンボが途切れる）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Stamina>(player).current = 4;  // finisher.staminaCost(5) 未満

  // activeEnd は windupSec+activeSec = 0.20
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.19, .comboQueued = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 4);

  // 満了まで進めるとコンボが途切れて Neutral へ戻る
  // recoveryEnd は windupSec+activeSec+recoveryBSec = 0.40
  const FrameData advance{.dt = 0.20};
  MotionSystem::Update(registry, advance);
  REQUIRE(
      std::holds_alternative<PlayerMotion::Neutral>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 transitions to MeleeFinisher "
    "immediately on new attack input during recovery"
) {
  // recovery中（elapsed >= activeEnd）の新規攻撃入力で即座に締め段へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.20) を既に過ぎている状態（comboQueued は未予約）
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.21}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"melee_finish");
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 transitions to Neutral when "
    "recoveryEnd exceeded without comboQueued"
) {
  // comboQueued が立っていない状態で recoveryEnd を超えたら Neutral へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // recoveryEnd は windupSec+activeSec+recoveryBSec = 0.40
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.39}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher elapsed increases but stays in "
    "MeleeFinisher"
) {
  // recoveryEnd 未満の間は MeleeFinisher のまま、elapsed が加算される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );

  const FrameData frameData{.dt = 0.1};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeFinisher>(motion).elapsed == Approx(0.1));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher spawns hitbox when entering active "
    "frame"
) {
  // 構え時間（windupSec）を超えた瞬間にヒットボックス（不可視）が生成される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );

  // windupSec(0.10) を跨ぐ dt
  const FrameData frameData{.dt = 0.11};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.valid(hitbox));
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));

  const auto& attack = registry.get<Attack>(hitbox);
  REQUIRE(attack.hitstopSec > 0.0);
}

TEST_CASE(
    "PlayerMotionSystem - Melee hitstopSec differs per stage, following "
    "config"
) {
  // 締め段は継続段より長いヒットストップ時間を持つ（コンボ段との連動）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );
  // windupSec(0.05) を跨ぐ dt
  MotionSystem::Update(registry, FrameData{.dt = 0.06});
  const auto stage0Hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  const double stage0HitstopSec = registry.get<Attack>(stage0Hitbox).hitstopSec;

  // 状態を直接差し替えるテストのため、通常の Tick が行うはずの解放を
  // 代わりに行っておく（次の締め段が新しい珠を生成できるようにするため）
  Hierarchy::Detach(registry, stage0Hitbox);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );
  // windupSec(0.10) を跨ぐ dt
  MotionSystem::Update(registry, FrameData{.dt = 0.11});
  const auto finisherHitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  const double finisherHitstopSec =
      registry.get<Attack>(finisherHitbox).hitstopSec;

  REQUIRE(stage0HitstopSec == Approx(0.05));
  REQUIRE(finisherHitstopSec == Approx(0.13));
  REQUIRE(finisherHitstopSec > stage0HitstopSec);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher destroys hitbox when entering "
    "recovery"
) {
  // 攻撃判定終了（windupSec+activeSec）を過ぎたらヒットボックスが解放される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.29}
  );

  // windupSec+activeSec(0.30) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher transitions to Neutral when "
    "recoveryEnd exceeded"
) {
  // recoveryEnd を超えたら Neutral へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // recoveryEnd は windupSec+activeSec+recoveryBSec = 0.50
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.49}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE("PlayerMotionSystem - MeleeFinisher ignores attack input") {
  // 締め段はコンボ継続を受け付けないため攻撃入力を無視し、
  // recoveryEnd 未満では MeleeFinisher のまま
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher ignores dash input during recovery"
) {
  // 締め段はキャンセル不可のため、後隙中のダッシュ入力を無視する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.30) を既に過ぎている状態
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.31}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 100);
}

TEST_CASE("PlayerMotionSystem - MeleeFinisher stops horizontal movement") {
  // MeleeFinisher 中は移動入力があっても横移動が止まる
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.1};
  frameData.input.moveAxis = Vec2{1.0, 0.0};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(0.0));
  REQUIRE(vel.d == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain hitbox is invisible while its light "
    "carries the visual"
) {
  // 継続段の判定は不可視（Drawable なし）、見た目は光1つが担う
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.0}
  );

  // windupSec(0.05) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));
  REQUIRE_FALSE(registry.all_of<Drawable>(hitbox));

  const auto lights = CollectChildOrbs<AttackLightOrb>(registry, player);
  REQUIRE(lights.size() == 1);
  const auto light = lights[0];
  REQUIRE(registry.all_of<Drawable, LocalOffset>(light));
  REQUIRE_FALSE(registry.all_of<Attack>(light));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher spawns one hitbox and two lights, "
    "spread by half lightGap at progress 0.0"
) {
  // 締め段は判定1つ・光2つを持ち、光は Attack を持たない。進行度0.0では
  // lightGap の半分ずつ上下へ開く
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.0}
  );

  // windupSec(0.10) ちょうどまで進め、progress 0.0 にする
  const FrameData frameData{.dt = 0.10};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeFinisher>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));
  REQUIRE_FALSE(registry.all_of<Drawable>(hitbox));

  const auto lights = CollectChildOrbs<AttackLightOrb>(registry, player);
  REQUIRE(lights.size() == 2);
  for (const auto light : lights) {
    REQUIRE(registry.all_of<Drawable, LocalOffset>(light));
    REQUIRE_FALSE(registry.all_of<Attack>(light));
  }

  // capMidH(40.0)、lightGap(36.0) の半分ずつ上下に開く
  constexpr double kCapMidH = 40.0;
  constexpr double kHalfLightGap = 36.0 / 2.0;
  const auto light0 = FindLightOrbByIndex(registry, player, 0);
  const auto light1 = FindLightOrbByIndex(registry, player, 1);
  const auto& offset0 = registry.get<LocalOffset>(light0);
  const auto& offset1 = registry.get<LocalOffset>(light1);
  REQUIRE(offset0.h == Approx(kCapMidH - kHalfLightGap));
  REQUIRE(offset1.h == Approx(kCapMidH + kHalfLightGap));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain hands its light over to FadeOut when "
    "leaving active frame"
) {
  // 攻撃判定終了後、光エンティティも Attack を外され親から切り離されて
  // FadeOut へ引き渡される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto light = registry.create();
  registry.emplace<LocalOffset>(light);
  registry.emplace<Drawable>(light, CircleDrawable{.radius = 20.0});
  registry.emplace<AttackOrb>(light);
  registry.emplace<AttackLightOrb>(light, AttackLightOrb{.index = 0});
  Hierarchy::Attach(registry, player, light);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.10}
  );

  // windupSec+activeSec(0.15) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  REQUIRE(CollectChildOrbs<AttackLightOrb>(registry, player).isEmpty());
  REQUIRE(registry.valid(light));
  REQUIRE(registry.all_of<FadeOut>(light));
  // Hierarchy::Detach は Hierarchy 自体は残し、親子のリンクと LocalOffset
  // を外す
  REQUIRE(registry.get<Hierarchy>(light).parent() == entt::entity{entt::null});
  REQUIRE_FALSE(registry.all_of<LocalOffset>(light));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeFinisher hands both lights over to FadeOut "
    "when leaving active frame"
) {
  // 締め段も光すべてが FadeOut へ引き渡される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto light0 = registry.create();
  registry.emplace<LocalOffset>(light0);
  registry.emplace<Drawable>(light0, CircleDrawable{.radius = 25.0});
  registry.emplace<AttackOrb>(light0);
  registry.emplace<AttackLightOrb>(light0, AttackLightOrb{.index = 0});
  Hierarchy::Attach(registry, player, light0);

  const auto light1 = registry.create();
  registry.emplace<LocalOffset>(light1);
  registry.emplace<Drawable>(light1, CircleDrawable{.radius = 25.0});
  registry.emplace<AttackOrb>(light1);
  registry.emplace<AttackLightOrb>(light1, AttackLightOrb{.index = 1});
  Hierarchy::Attach(registry, player, light1);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeFinisher{.elapsed = 0.29}
  );

  // windupSec+activeSec(0.30) を跨ぐ dt
  const FrameData frameData{.dt = 0.06};
  MotionSystem::Update(registry, frameData);

  REQUIRE(CollectChildOrbs<AttackLightOrb>(registry, player).isEmpty());
  for (const auto light : {light0, light1}) {
    REQUIRE(registry.valid(light));
    REQUIRE(registry.all_of<FadeOut>(light));
    // Hierarchy::Detach は Hierarchy 自体は残し、親子のリンクと LocalOffset
    // を外す
    REQUIRE(
        registry.get<Hierarchy>(light).parent() == entt::entity{entt::null}
    );
    REQUIRE_FALSE(registry.all_of<LocalOffset>(light));
  }
}

TEST_CASE("PlayerMotionSystem - dash input transitions Neutral to Dash") {
  // ダッシュ入力で Neutral から Dash へ遷移し、ST が1回分消費される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData frameData{};
  frameData.input.dashDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  const auto& dash = std::get<PlayerMotion::Dash>(motion);
  REQUIRE(dash.elapsed == Approx(0.0));
  REQUIRE_FALSE(dash.air);

  // dash.staminaCost(20) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 80);
}

TEST_CASE(
    "PlayerMotionSystem - dash input is ignored when stamina is "
    "insufficient"
) {
  // ST不足の場合はダッシュ入力を無視し Neutral のまま、ST も減らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Stamina>(player).current = 10;

  FrameData frameData{};
  frameData.input.dashDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 10);
}

TEST_CASE(
    "PlayerMotionSystem - dash input grants Invincible from the transition "
    "frame through the dash"
) {
  // 遷移したフレームから Invincible を持ち、ダッシュ中（activeEnd 前）も続く
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  FrameData dashInput{};
  dashInput.input.dashDown = true;
  MotionSystem::Update(registry, dashInput);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
  REQUIRE(registry.all_of<Invincible>(player));

  // dash.timeline.windupSec(0.0) + activeSec(0.15) = 0.15 未満
  MotionSystem::Update(registry, FrameData{.dt = 0.1});

  REQUIRE(registry.all_of<Invincible>(player));
  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE(
    "PlayerMotionSystem - Dash removes Invincible when entering recovery"
) {
  // activeEnd(0.15) を超えた時点で Invincible が除去される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.emplace<Invincible>(player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.14}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  REQUIRE_FALSE(registry.all_of<Invincible>(player));
}

TEST_CASE(
    "PlayerMotionSystem - Dash moves in facing direction when no move "
    "input"
) {
  // ダッシュ中に移動入力がない場合は facingRight 方向へ移動する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<SpriteAnimation>(player).facingRight = true;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.0}
  );

  const FrameData frameData{.dt = 0.05};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  // dash.speed(500.0)
  REQUIRE(vel.w == Approx(500.0));
  REQUIRE(vel.d == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - Dash moves in free direction when input given"
) {
  // ダッシュ中にフリー方向の移動入力があればその方向へ移動する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.0}
  );

  FrameData frameData{.dt = 0.05};
  frameData.input.moveAxis = Vec2{0.0, 1.0};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.w == Approx(0.0));
  REQUIRE(vel.d == Approx(500.0));
}

TEST_CASE(
    "PlayerMotionSystem - Dash attack input during recovery B transitions "
    "to DashAttack on the next frame"
) {
  // 後隙B中（recoveryAEnd 以降）の近接攻撃入力は、そのフレームでは遷移せず
  // 次フレームでダッシュ攻撃へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.15) + recoveryASec(0.15) = 0.30 が recoveryAEnd
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.29}
  );

  FrameData frameData{.dt = 0.02};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );

  MotionSystem::Update(registry, FrameData{.dt = 0.01});

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::DashAttack>(motion));
  REQUIRE_FALSE(std::get<PlayerMotion::DashAttack>(motion).air);
}

TEST_CASE(
    "PlayerMotionSystem - Dash cancels into Dash on dash input during "
    "recovery B"
) {
  // 後隙B中（recoveryAEnd 以降）のダッシュ入力で Dash へキャンセルする
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.29}
  );

  FrameData frameData{.dt = 0.02};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  REQUIRE(
      std::get<PlayerMotion::Dash>(motion).elapsed == Approx(0.0).margin(0.001)
  );
}

TEST_CASE(
    "PlayerMotionSystem - Dash grants Invincible on the frame it cancels "
    "into Dash"
) {
  // 後隙B（Invincible なし）からの再ダッシュ直後に Invincible を持つ
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.29}
  );

  FrameData frameData{.dt = 0.02};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
  REQUIRE(registry.all_of<Invincible>(player));
}

TEST_CASE(
    "PlayerMotionSystem - Dash re-dashes when dashQueued upon entering "
    "recovery B"
) {
  // ダッシュ中に予約された再ダッシュが後隙B入りで発動する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // dashQueued = true（ダッシュ中の入力で予約済み）、後隙Aの末端
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.29, .dashQueued = true}
  );
  // 1回目のダッシュが最終フレームで停止済みの状態（3フレーム・7fps）
  auto& anim = registry.get<SpriteAnimation>(player);
  anim.currentClip = U"dash";
  anim.elapsed = 0.43;

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  REQUIRE(
      std::get<PlayerMotion::Dash>(motion).elapsed == Approx(0.0).margin(0.001)
  );
  // 同名クリップでも再生位置が先頭へ戻る
  REQUIRE(
      registry.get<SpriteAnimation>(player).elapsed == Approx(0.0).margin(0.001)
  );
}

TEST_CASE(
    "PlayerMotionSystem - Dash transitions to Neutral at recovery B end "
    "even when dashAttackQueued"
) {
  // recoveryBEnd を超えたら dashAttackQueued の有無に関わらず Neutral へ戻る
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // recoveryBEnd は windupSec+activeSec+recoveryASec+recoveryBSec = 0.45
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.44, .dashAttackQueued = true}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 recovery dash input cancels "
    "into Dash"
) {
  // MeleeChain（1段目）の後隙中にダッシュ入力があるとダッシュへキャンセルする
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.15) を既に過ぎている状態
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.16}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  REQUIRE_FALSE(std::get<PlayerMotion::Dash>(motion).air);
  REQUIRE(registry.get<Stamina>(player).current == 80);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 1 recovery dash input cancels "
    "into Dash"
) {
  // MeleeChain（2段目）の後隙中にダッシュ入力があるとダッシュへキャンセルする
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  // activeEnd(0.20) を既に過ぎている状態
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 1, .elapsed = 0.21}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 80);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain stage 0 dash cancel releases the "
    "leftover hitbox"
) {
  // 後隙入りと同じフレームのダッシュ入力でキャンセルしても、
  // ヒットボックスは解放されて残らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  // activeEnd(0.15) を跨ぐ dt でヒットボックスが解放される
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.14}
  );

  FrameData frameData{.dt = 0.02};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
}

TEST_CASE(
    "PlayerMotionSystem - airborne player dash input transitions Neutral to "
    "air Dash"
) {
  // 空中でのダッシュ入力で Neutral から Dash（air=true）へ遷移し、
  // ST が1回分消費される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;

  FrameData frameData{};
  frameData.input.dashDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  const auto& dash = std::get<PlayerMotion::Dash>(motion);
  REQUIRE(dash.air);
  REQUIRE(dash.elapsed == Approx(0.0));

  // dash.staminaCost(20) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 80);
}

TEST_CASE(
    "PlayerMotionSystem - airborne dash input is ignored when stamina is "
    "insufficient"
) {
  // ST不足の場合は空中ダッシュ入力を無視し Neutral のまま、ST も減らない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;
  registry.get<Stamina>(player).current = 10;

  FrameData frameData{};
  frameData.input.dashDown = true;

  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
  REQUIRE(registry.get<Stamina>(player).current == 10);
}

TEST_CASE(
    "PlayerMotionSystem - air dash input grants Invincible from the "
    "transition frame through the dash"
) {
  // 遷移したフレームから Invincible を持ち、ダッシュ中（activeEnd 前）も続く
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）

  FrameData dashInput{};
  dashInput.input.dashDown = true;
  MotionSystem::Update(registry, dashInput);

  const auto& afterTransition = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(afterTransition));
  REQUIRE(std::get<PlayerMotion::Dash>(afterTransition).air);
  REQUIRE(registry.all_of<Invincible>(player));

  // dash.timeline.windupSec(0.0) + activeSec(0.15) = 0.15 未満
  MotionSystem::Update(registry, FrameData{.dt = 0.1});

  REQUIRE(registry.all_of<Invincible>(player));
  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE(
    "PlayerMotionSystem - air Dash removes Invincible when entering "
    "recovery"
) {
  // activeEnd(0.15) を超えた時点で Invincible が除去される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）

  registry.emplace<Invincible>(player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.14, .air = true}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  REQUIRE_FALSE(registry.all_of<Invincible>(player));
}

TEST_CASE(
    "PlayerMotionSystem - air Dash fixes vertical velocity to zero during "
    "dash movement"
) {
  // ダッシュ移動区間中は垂直速度が 0 に固定される（暫定仕様）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;    // 空中（接地遷移を避ける）
  registry.get<Velocity>(player).h = -200.0;  // 落下中を模した垂直速度
  registry.get<SpriteAnimation>(player).facingRight = true;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.0, .air = true}
  );

  const FrameData frameData{.dt = 0.05};
  MotionSystem::Update(registry, frameData);

  const auto& vel = registry.get<Velocity>(player);
  REQUIRE(vel.h == Approx(0.0));
  // dash.speed(500.0)
  REQUIRE(vel.w == Approx(500.0));
}

TEST_CASE(
    "PlayerMotionSystem - air Dash transitions to Landing when player "
    "lands"
) {
  // 移動・後隙中いずれでも接地したら Landing へ強制遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 0.0;  // 接地
  registry.emplace<Invincible>(player);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.1, .air = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Landing>(motion));
  // 接地遷移時に Invincible が残らないよう除去される
  REQUIRE_FALSE(registry.all_of<Invincible>(player));

  const auto& landing = std::get<PlayerMotion::Landing>(motion);
  REQUIRE(landing.timer == Approx(0.20));
}

TEST_CASE(
    "PlayerMotionSystem - ground Dash does not transition to Landing even "
    "when airborne"
) {
  // 地上 Dash（air=false）は接地遷移を持たないため、空中にいても Landing
  // へは遷移しない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.1, .air = false}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - air Dash transitions to Neutral on recovery "
    "timeout while still airborne"
) {
  // 接地せずに後隙が満了した場合はタイマー満了で Neutral へ戻る
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 500.0;  // 十分な高さで着地しない

  // recoveryBEnd は windupSec+activeSec+recoveryASec+recoveryBSec = 0.45
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.44, .air = true}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - air Dash attack input during recovery B "
    "transitions to air DashAttack on the next frame"
) {
  // 後隙B中（recoveryAEnd 以降）の近接攻撃入力は、次フレームで
  // 空中ダッシュ攻撃（air=true）へ遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）

  // activeEnd(0.15) + recoveryASec(0.15) = 0.30 が recoveryAEnd
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Dash{.elapsed = 0.29, .air = true}
  );

  FrameData frameData{.dt = 0.02};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );

  MotionSystem::Update(registry, FrameData{.dt = 0.01});

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::DashAttack>(motion));
  REQUIRE(std::get<PlayerMotion::DashAttack>(motion).air);
}

TEST_CASE(
    "PlayerMotionSystem - air Dash re-dashes when dashQueued upon entering "
    "recovery B"
) {
  // 空中ダッシュにも再ダッシュ予約（dashQueued）が働く（地上と仕様を揃える）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）

  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::Dash{.elapsed = 0.29, .air = true, .dashQueued = true}
  );
  // 1回目のダッシュが最終フレームで停止済みの状態（3フレーム・7fps）
  auto& anim = registry.get<SpriteAnimation>(player);
  anim.currentClip = U"dash";
  anim.elapsed = 0.43;

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
  const auto& dash = std::get<PlayerMotion::Dash>(motion);
  REQUIRE(dash.air);
  REQUIRE(dash.elapsed == Approx(0.0).margin(0.001));
  // 同名クリップでも再生位置が先頭へ戻る
  REQUIRE(
      registry.get<SpriteAnimation>(player).elapsed == Approx(0.0).margin(0.001)
  );
}

TEST_CASE(
    "PlayerMotionSystem - air Dash transitions to air DashAttack when "
    "dashAttackQueued at recovery A end"
) {
  // 後隙A終了時に予約済みなら空中ダッシュ攻撃（DashAttack、air=true）へ
  // 遷移し、方向を引き継ぐ
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）

  // recoveryAEnd(0.30) を跨ぐ dt
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::Dash{
          .elapsed = 0.29,
          .air = true,
          .dashAttackQueued = true,
          .lastDashDir = Vec2{0.0, 1.0}
      }
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::DashAttack>(motion));

  const auto& dashAttack = std::get<PlayerMotion::DashAttack>(motion);
  REQUIRE(dashAttack.air);
  REQUIRE(dashAttack.elapsed == Approx(0.0));
  REQUIRE(
      FindChildOrb<AttackHitboxOrb>(registry, player) ==
      entt::entity{entt::null}
  );
  REQUIRE(dashAttack.dashDir.x == Approx(0.0));
  REQUIRE(dashAttack.dashDir.y == Approx(1.0));

  REQUIRE(registry.get<SpriteAnimation>(player).currentClip == U"dash_attack");
  // dashAttack.staminaCost(12) 分が消費される
  REQUIRE(registry.get<Stamina>(player).current == 88);
}

TEST_CASE(
    "PlayerMotionSystem - Dash stays until expiry when stamina is "
    "insufficient for DashAttack"
) {
  // 予約済みでもST不足なら DashAttack へ遷移せず、満了で Neutral へ戻る
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;  // 空中（接地遷移を避ける）
  registry.get<Stamina>(player).current =
      11;  // dashAttack.staminaCost(12) 未満

  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::Dash{
          .elapsed = 0.29,
          .air = true,
          .dashAttackQueued = true,
          .lastDashDir = Vec2{0.0, 1.0}
      }
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  REQUIRE(
      std::holds_alternative<PlayerMotion::Dash>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
  REQUIRE(registry.get<Stamina>(player).current == 11);

  // recoveryBEnd(0.45) まで進めると、DashAttack を経ずに Neutral へ戻る
  MotionSystem::Update(registry, FrameData{.dt = 0.15});

  REQUIRE(
      std::holds_alternative<PlayerMotion::Neutral>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
  REQUIRE(registry.get<Stamina>(player).current == 11);
}

TEST_CASE(
    "PlayerMotionSystem - air DashAttack spawns hitbox and moves along w-d "
    "orbit during active frame"
) {
  // 攻撃判定区間でヒットボックスが生成され、w-d 平面上の円軌道で移動する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 100.0;  // 空中（接地遷移を避ける）

  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::DashAttack{
          .elapsed = 0.0, .air = true, .dashDir = Vec2{1.0, 0.0}
      }
  );

  // windupSec(0.05) を跨ぎ、activeSec(0.20) 中の進行度 0.25 地点まで進める
  const FrameData frameData{.dt = 0.10};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::DashAttack>(motion));
  const auto hitbox = FindChildOrb<AttackHitboxOrb>(registry, player);
  REQUIRE(hitbox != entt::entity{entt::null});
  REQUIRE(registry.valid(hitbox));
  REQUIRE(registry.all_of<Collider, Attack, LocalOffset>(hitbox));

  // 進行度0.25 → 円上の点（w=0、h=capMidH(40.0)、d=orbitRadius(30.0)）
  const auto& localOffset = registry.get<LocalOffset>(hitbox);
  REQUIRE(localOffset.w == Approx(0.0).margin(0.001));
  REQUIRE(localOffset.h == Approx(40.0));
  REQUIRE(localOffset.d == Approx(30.0));

  const auto& attack = registry.get<Attack>(hitbox);
  REQUIRE(attack.damage == 20);
}

TEST_CASE(
    "PlayerMotionSystem - air DashAttack transitions to Landing when "
    "player lands, destroying leftover hitbox"
) {
  // 後隙中でも接地したら Landing へ強制遷移し、ヒットボックスは破棄される
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 0.0;  // 接地

  const auto hitbox = registry.create();
  registry.emplace<LocalOffset>(hitbox);
  registry.emplace<Collider>(hitbox);
  registry.emplace<AttackOrb>(hitbox);
  registry.emplace<AttackHitboxOrb>(hitbox);
  Hierarchy::Attach(registry, player, hitbox);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::DashAttack{.elapsed = 0.1, .air = true}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Landing>(motion));
  // ヒットボックスは即座に破棄せず、Attack を外して FadeOut
  // へ引き渡す（親からも切り離される）
  REQUIRE(registry.valid(hitbox));
  REQUIRE_FALSE(registry.all_of<Attack>(hitbox));
  REQUIRE(registry.all_of<FadeOut>(hitbox));
  REQUIRE(registry.get<Hierarchy>(hitbox).parent() == entt::entity{entt::null});
  REQUIRE_FALSE(registry.all_of<LocalOffset>(hitbox));

  const auto& landing = std::get<PlayerMotion::Landing>(motion);
  REQUIRE(landing.timer == Approx(0.20));
}

TEST_CASE(
    "PlayerMotionSystem - ground DashAttack does not transition to Landing "
    "even when airborne"
) {
  // 地上 DashAttack（air=false）は接地遷移を持たない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h =
      0.0;  // 接地していても air=false なら無関係

  MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::DashAttack{.elapsed = 0.1, .air = false}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::DashAttack>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - air DashAttack transitions to Neutral on "
    "recovery timeout while still airborne"
) {
  // 接地せずに後隙が満了した場合はタイマー満了で Neutral へ戻る
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 500.0;  // 十分な高さで着地しない

  // recoveryEnd は windupSec+activeSec+recoveryASec+recoveryBSec(0)
  // = 0.05+0.20+0.20 = 0.45
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::DashAttack{.elapsed = 0.44, .air = true}
  );

  const FrameData frameData{.dt = 0.02};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - Hitstop freezes MeleeChain elapsed and keeps the "
    "same hitbox"
) {
  // Hitstop 中は dt = 0 で Tick されるため、elapsed もヒットボックスの再生成も
  // 起きない
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.emplace<Hitstop>(player, Hitstop{.remaining = 0.05});

  const auto hitbox = MakeDummyHitboxOrb(registry, player);
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.06}
  );

  const FrameData frameData{.dt = 0.1};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).elapsed == Approx(0.06));
  REQUIRE(FindChildOrb<AttackHitboxOrb>(registry, player) == hitbox);
  REQUIRE(registry.valid(hitbox));
}

TEST_CASE(
    "PlayerMotionSystem - Hitstop still lets attackDown set comboQueued "
    "during active frame"
) {
  // dt = 0 でも input は読まれるため、停止中の攻撃入力は予約として拾える
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.emplace<Hitstop>(player, Hitstop{.remaining = 0.05});

  // windupSec(0.05) を超え activeEnd(0.15) 未満（active区間）
  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.10}
  );

  FrameData frameData{.dt = 0.1};
  frameData.input.attackDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  const auto& chain = std::get<PlayerMotion::MeleeChain>(motion);
  // elapsed は凍結されたまま
  REQUIRE(chain.elapsed == Approx(0.10));
  REQUIRE(chain.comboQueued);
}

TEST_CASE(
    "PlayerMotionSystem - MeleeChain resumes and transitions to next stage "
    "once Hitstop clears"
) {
  // 停止中は次段への遷移が起きず、Hitstop 除去後の後隙Bで初めて遷移する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.emplace<Hitstop>(player, Hitstop{.remaining = 0.05});

  // activeEnd(0.15) 手前、次段への予約は既に立っている
  registry.replace<PlayerMotion::Variant>(
      player,
      PlayerMotion::MeleeChain{.stage = 0, .elapsed = 0.14, .comboQueued = true}
  );

  // 停止中：dt を与えても elapsed は凍結されたまま、まだ MeleeChain stage 0
  MotionSystem::Update(registry, FrameData{.dt = 0.1});
  {
    const auto& motion = registry.get<PlayerMotion::Variant>(player);
    const auto& chain = std::get<PlayerMotion::MeleeChain>(motion);
    REQUIRE(chain.stage == 0);
    REQUIRE(chain.elapsed == Approx(0.14));
  }

  // 停止解除後：activeEnd を跨いで後隙Bへ入り、予約済みの次段へ遷移する
  registry.remove<Hitstop>(player);
  MotionSystem::Update(registry, FrameData{.dt = 0.02});

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::MeleeChain>(motion));
  REQUIRE(std::get<PlayerMotion::MeleeChain>(motion).stage == 1);
}

TEST_CASE("PlayerMotionSystem - Stagger timer expiry transitions to Neutral") {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Stagger{.timer = 0.1}
  );

  const FrameData frameData{.dt = 0.5};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE("PlayerMotionSystem - Stagger cancels into Dash on dash input") {
  // Stagger は全区間でキャンセルを受ける
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Stagger{.timer = 0.1}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
}

TEST_CASE(
    "PlayerMotionSystem - Stagger ignores dash input when stamina is "
    "insufficient"
) {
  // ST不足なら無視して硬直を続ける（タイマーは減り続ける）
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<Stamina>(player).current = 10;

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Stagger{.timer = 0.1}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Stagger>(motion));
  REQUIRE(std::get<PlayerMotion::Stagger>(motion).timer == Approx(0.09));
}

TEST_CASE(
    "PlayerMotionSystem - Knockback transitions to Downed when grounded and "
    "vertical velocity has stopped rising"
) {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 0.0;
  registry.get<Velocity>(player).h = -10.0;
  registry.get<Velocity>(player).w = 100.0;

  registry.replace<PlayerMotion::Variant>(player, PlayerMotion::Knockback{});

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Downed>(motion));
  // downSec(0.50)
  REQUIRE(std::get<PlayerMotion::Downed>(motion).timer == Approx(0.50));
  REQUIRE(registry.get<Velocity>(player).w == Approx(0.0));
}

TEST_CASE(
    "PlayerMotionSystem - Knockback stays airborne and keeps granting "
    "Invincible"
) {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.get<WorldPos>(player).h = 50.0;

  registry.replace<PlayerMotion::Variant>(player, PlayerMotion::Knockback{});

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  REQUIRE(registry.all_of<Invincible>(player));
  REQUIRE(
      std::holds_alternative<PlayerMotion::Knockback>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE(
    "PlayerMotionSystem - Downed timer expiry transitions to GetUp and "
    "removes Invincible"
) {
  // 起き上がりは無敵ではないため、Downed からの遷移時に Invincible を除去する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);
  registry.emplace<Invincible>(player);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Downed{.timer = 0.1}
  );

  const FrameData frameData{.dt = 0.5};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::GetUp>(motion));
  // getUpSec(0.30)
  REQUIRE(std::get<PlayerMotion::GetUp>(motion).timer == Approx(0.30));
  REQUIRE_FALSE(registry.all_of<Invincible>(player));
}

TEST_CASE("PlayerMotionSystem - Downed grants Invincible every frame") {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::Downed{.timer = 1.0}
  );

  const FrameData frameData{.dt = 0.01};
  MotionSystem::Update(registry, frameData);

  REQUIRE(registry.all_of<Invincible>(player));
  REQUIRE(
      std::holds_alternative<PlayerMotion::Downed>(
          registry.get<PlayerMotion::Variant>(player)
      )
  );
}

TEST_CASE("PlayerMotionSystem - GetUp timer expiry transitions to Neutral") {
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::GetUp{.timer = 0.1}
  );

  const FrameData frameData{.dt = 0.5};
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Neutral>(motion));
}

TEST_CASE("PlayerMotionSystem - GetUp cancels into Dash on dash input") {
  // GetUp は全区間でキャンセルを受ける
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(
      player, PlayerMotion::GetUp{.timer = 0.1}
  );

  FrameData frameData{.dt = 0.01};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dash>(motion));
}

TEST_CASE("PlayerMotionSystem - Dead is a terminal state that ignores input") {
  // 終端状態。入力を読まないため、ダッシュ入力があっても継続する
  entt::registry registry;
  SetupContext(registry);
  const auto player = MakePlayer(registry);

  registry.replace<PlayerMotion::Variant>(player, PlayerMotion::Dead{});

  FrameData frameData{.dt = 0.5};
  frameData.input.dashDown = true;
  MotionSystem::Update(registry, frameData);

  const auto& motion = registry.get<PlayerMotion::Variant>(player);
  REQUIRE(std::holds_alternative<PlayerMotion::Dead>(motion));
}

#endif
