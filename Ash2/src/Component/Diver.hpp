#pragma once

/// @brief 落ちて沈む動き（`DrawPos` と組で使う）
struct Diver {
  /// 今の下向きの速さ（px/秒）
  double speed;
};

/// @brief 水に入った `Diver`
struct Submerged {
  /// 次の泡を出すまでの残り秒数。0 以下になったら出す
  double bubbleWait;
};
