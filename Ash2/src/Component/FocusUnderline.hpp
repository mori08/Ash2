#pragma once

/// @brief 選択中のボタンの下線の伸び方（`DrawPos`・`DrawColor`・
/// `QuadDrawable` と組で使い、ボタンの子にする）
///
/// 幅 0 から `halfWidth` まで `growDuration` かけて伸び、伸びきったら静止する。
struct FocusUnderline {
  /// 作られてからの経過秒数
  double elapsed;
  /// 幅 0 から伸びきるまでの秒数
  double growDuration;
  /// 伸びきったときの半幅（px）
  double halfWidth;
  /// 中央の厚みの半分（px）
  double halfThickness;
};
