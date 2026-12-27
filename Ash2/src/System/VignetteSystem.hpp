#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

/// @brief ビネットの見た目の変化と揺れを進めるシステム
class VignetteSystem {
 public:
  /// @brief 変化と揺れを `dt` 秒進め、描画データに反映する
  /// @note どの Phase が動いていても、ヒットストップ中も、毎フレーム呼ぶ
  static void Update(entt::registry& registry, double dt);

  /// @brief 今の見た目から、指定した名前の見た目への変化を始める
  /// @param duration 変化の秒数（0 以上。0 ならすぐ切り替わる）
  /// @throw Error その名前の見た目がないとき
  static void StartTransition(
      entt::registry& registry, const String& name, double duration
  );

  /// @brief 見た目が変化の途中か
  [[nodiscard]] static bool IsTransitioning(const entt::registry& registry);
};
