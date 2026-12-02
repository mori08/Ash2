#pragma once

/// @brief 火の粉の動き（`DrawPos`・`DrawColor`・`ShadowedCircleDrawable`
/// と組で使う）
///
/// 上へ昇りながら、生まれた x を中心に横へ揺れる。
struct Spark {
  /// 昇る速さ（px/秒。奥行きの倍率を掛け済み）
  double riseSpeed;
  /// 生まれた位置の x 座標（px）
  double baseX;
  /// 横揺れの振れ幅（px。奥行きの倍率を掛け済み）
  double swayAmplitude;
  /// 横揺れの1往復の秒数
  double swayPeriod;
  /// 横揺れの出だしの位相（ラジアン）
  double swayPhase;
  /// 生まれてからの経過秒数
  double age;
  /// 画面の上端から出てから消すまでの余裕（px）
  double offscreenMargin;
};
