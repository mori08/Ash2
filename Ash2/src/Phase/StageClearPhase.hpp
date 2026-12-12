#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "IPhase.hpp"

/// @brief ステージクリアの結果表示フェーズ
class StageClearPhase : public IPhase {
 public:
  /// @brief StageClearPhase の生成パラメータ（引数なし）
  struct Param {};

  StageClearPhase() = default;

  explicit StageClearPhase(const Param& /*param*/) : StageClearPhase() {}

  /// @brief 経過時間を 0 に戻す
  void onAfterPush(entt::registry& registry) override;

  /// @brief 演出を進め、表示秒数を過ぎたら TestMenuPhase へ Reset する
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) override;

 private:
  /// 表示開始からの経過時間（秒）
  double m_elapsed = 0.0;
};
