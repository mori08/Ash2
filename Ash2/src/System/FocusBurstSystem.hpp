#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"

/// @brief ボタンが選ばれた瞬間に、そのボタンの周りで泡を出すシステム
class FocusBurstSystem {
 public:
  /// @brief `focusEntered` があれば、そのボタンの周りに泡を `config.count`
  /// 個出す
  ///
  /// 割れる位置・距離・速さ・半径は乱数で `config` の範囲から選ぶ。
  /// @param focusEntered このフレームに選択が移った先のボタン
  /// @param bubbleConfig 色・奥行きの倍率・割れるときの不透明度を共有する
  /// @param area 沼の範囲（上端が水面、下端が画面の下端）
  /// @note `focusEntered` は `DrawPos` を持つこと。割れる位置は `area` の
  /// 縦の範囲内であること
  static void Spawn(
      entt::registry& registry, const FrameData& frameData,
      Optional<entt::entity> focusEntered, const FocusBurstConfig& config,
      const BubbleConfig& bubbleConfig, const RectF& area
  );
};
