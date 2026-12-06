#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"

/// @brief 選択中のボタンの下に、横に伸びる下線を出すシステム
class FocusUnderlineSystem {
 public:
  /// @brief 下線を付け替え、伸ばす
  ///
  /// 次の順で行う。
  /// 1. 親が `Focused` を持たない下線を破棄する
  /// 2. `focusEntered` があれば、そのボタンの子として幅 0 の下線を作る
  /// 3. すべての下線の時間を進め、半幅を変える
  /// @param focusEntered このフレームに選択が移った先のボタン
  /// @note `focusEntered` は `DrawPos` を持ち、`Focused`
  /// を持つこと。下線の位置は 作るときのボタンの `DrawPos`
  /// から決め、以降は追従しない。作ったフレームでも 時間を進めるため、`dt`
  /// 分だけ伸びた状態で現れる
  static void Update(
      entt::registry& registry, double dt, Optional<entt::entity> focusEntered,
      const FocusUnderlineConfig& config
  );
};
