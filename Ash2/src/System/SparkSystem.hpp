#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/BubbleSystem.hpp"

/// @brief 泡が割れた所と着水した所に火の粉を出し、昇らせ、消すシステム
class SparkSystem {
 public:
  /// @brief 割れた泡ごとに火の粉を1つ作る
  /// @note 経過 0 秒で作る。奥（上）の火の粉ほど小さく遅い。生まれた
  /// フレームで時間を進めないよう、`Update` の後に呼ぶ
  static void Spawn(
      entt::registry& registry, const FrameData& frameData,
      const Array<SurfacePoint>& pops, const SparkConfig& config
  );

  /// @brief 水に入った所から、火の粉を上へ扇形に飛び散らせる
  /// @param center 水に入った位置。`depthRate` は泡と同じ奥行きの割合
  /// @param halfWidth 火の粉が出る範囲の、中心から左右の端まで（px）
  /// @note `Spawn` と同じく `Update` の後に呼ぶ
  static void SpawnSplash(
      entt::registry& registry, const FrameData& frameData,
      const SurfacePoint& center, double halfWidth, const SparkConfig& config,
      const SparkSplashConfig& splash
  );

  /// @brief 火の粉を昇らせて横に揺らし、画面の上に出たものを消す
  static void Update(entt::registry& registry, double dt);
};
