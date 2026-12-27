#pragma once
#include <Siv3D.hpp>

#include "IPhase.hpp"

/// @brief ビネットの見た目を変えるフェーズ
class VignettePhase : public IPhase {
 public:
  /// @brief VignettePhase の生成パラメータ
  struct Param {
    /// 行き先の見た目の名前
    String lookName;
    /// 変化の秒数（0 以上）
    double duration;
    /// 変わり終わるまで Pop を待つか
    bool wait;
  };

  explicit VignettePhase(Param param);

  /// @brief 変化を始める
  /// @throw Error `lookName` の見た目がないとき
  void onAfterPush(entt::registry& registry) override;

  /// @return `wait` が真で変化の途中なら None、それ以外は Pop
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) override;

 private:
  /// 生成時に受け取ったパラメータ
  Param m_param;
};
