#pragma once
#include <Siv3D.hpp>

#include "Config/VignetteConfig.hpp"

/// @brief ビネットの見た目の変化と揺れの状態
struct Vignette {
  /// 行き先の見た目の名前
  // 値の写しで持つと、設定の再読込が反映されない
  String target;
  /// 変化を始めた時点の見た目の写し（変化の完了後は使わない）
  VignetteLook from{};
  /// 変化にかける秒数（0 ならすぐ切り替わる）
  double duration = 0.0;
  /// 変化の経過秒数（`duration` が上限）
  double elapsed = 0.0;
  /// 揺れの位相（1周期を 1.0 とした 0 以上 1 未満）
  double swayPhase = 0.0;
};
