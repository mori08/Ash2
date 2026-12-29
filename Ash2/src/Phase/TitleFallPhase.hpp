#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "IPhase.hpp"

/// @brief 開始演出で主人公を登場させ、水に入るまで待つフェーズ
/// @note 主人公を動かすのも破棄するのも `TitlePhase` なので、その内側のスタック
/// でだけ動く
class TitleFallPhase : public IPhase {
 public:
  /// @brief TitleFallPhase の生成パラメータ（引数なし）
  struct Param {};

  TitleFallPhase() = default;

  explicit TitleFallPhase(const Param& /*param*/) : TitleFallPhase() {}

  /// @brief 主人公を生成する
  void onAfterPush(entt::registry& registry) override;

  /// @return 主人公が水に入ったら Pop、それまでは None
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) override;

 private:
  /// 主人公のエンティティ
  entt::entity m_diver = entt::null;
};
