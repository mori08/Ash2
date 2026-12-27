#pragma once
#include <entt/entt.hpp>

/// @brief ビネットのエンティティを生成するファクトリ
class VignetteFactory {
 public:
  /// @brief 見た目が `none` のビネットを生成する
  /// @note ゲーム全体で1つだけ作り、破棄しない
  static entt::entity Create(entt::registry& registry);
};
