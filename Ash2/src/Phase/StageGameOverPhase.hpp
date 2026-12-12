#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "IPhase.hpp"

/// @brief プレイヤー撃破の結果表示フェーズ
class StageGameOverPhase : public IPhase {
 public:
  /// @brief StageGameOverPhase の生成パラメータ（引数なし）
  struct Param {};

  StageGameOverPhase() = default;

  explicit StageGameOverPhase(const Param& /*param*/) : StageGameOverPhase() {}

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
