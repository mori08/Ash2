#pragma once
#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"

/// @brief 開始演出で落ちて沈む主人公を生成するファクトリ
class DiverFactory {
 public:
  /// @brief 画面の上の外に、倒れた姿の主人公を生成する
  /// @note `AnimationDataRegistry` が `registry.ctx()` にあること
  [[nodiscard]] static entt::entity Create(
      entt::registry& registry, const DiveConfig& config
  );
};
