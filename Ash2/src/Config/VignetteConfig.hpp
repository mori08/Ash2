#pragma once
#include <Siv3D.hpp>

/// @brief ビネットの見た目1つ分（色は黒）
struct VignetteLook {
  /// 一番暗くなる楕円の横幅（px。0 より大きい）
  double width;
  /// 一番暗くなる楕円の縦幅（px。0 以上。0 で中央まで暗くなる）
  double height;
  /// 縦方向のぼかし幅（px。0 より大きい）
  double blur;
  /// 濃さ（0 で効果なし、1 で真っ黒）
  double strength;
  /// 横幅・縦幅に足し引きする揺れの最大量（px。0 以上、横幅未満）
  double swayAmplitude;
  /// 揺れの1往復の秒数（0 より大きい）
  double swayPeriod;
};

/// @brief 名前を付けたビネットの見た目の一覧
struct VignetteConfig {
  /// 見た目の名前 → 見た目
  HashTable<String, VignetteLook> looks;

  /// @brief 名前に対応する見た目を返す
  /// @throw Error その名前の見た目がないとき
  [[nodiscard]] const VignetteLook& look(const String& name) const;

  /// @brief TOML からビネットの設定を生成する
  /// @throw Error 必須キーの欠落・型違い、値が範囲外、`none` がないとき
  [[nodiscard]] static VignetteConfig FromToml(const TOMLValue& toml);
};
