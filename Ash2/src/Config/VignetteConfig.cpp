#include "Config/VignetteConfig.hpp"

#include "Config/TomlTable.hpp"

namespace {

/// @brief TOML のテーブル1つから見た目を生成する
/// @throw Error 必須キーの欠落・型違い、値が範囲外のとき
[[nodiscard]] VignetteLook ParseLook(const TOMLValue& toml) {
  const TomlTable t{toml};
  const VignetteLook look{
      .width = t.get<double>(U"width"),
      .height = t.get<double>(U"height"),
      .blur = t.get<double>(U"blur"),
      .strength = t.get<double>(U"strength"),
      .swayAmplitude = t.get<double>(U"sway_amplitude"),
      .swayPeriod = t.get<double>(U"sway_period"),
  };
  // width と blur はシェーダーが割る数、swayPeriod は揺れの位相が割る数
  if (look.width <= 0.0 || look.blur <= 0.0 || look.swayPeriod <= 0.0) {
    throw Error{U"ビネットの width か blur か sway_period が 0 以下"};
  }
  if (look.height < 0.0) {
    throw Error{U"ビネットの height が負"};
  }
  if (look.strength < 0.0 || look.strength > 1.0) {
    throw Error{U"ビネットの strength が 0 以上 1 以下でない"};
  }
  // 揺れで横幅が 0 以下にならないようにする
  if (look.swayAmplitude < 0.0 || look.swayAmplitude >= look.width) {
    throw Error{U"ビネットの sway_amplitude が 0 以上 width 未満でない"};
  }
  return look;
}

}  // namespace

const VignetteLook& VignetteConfig::look(const String& name) const {
  const auto it = looks.find(name);
  if (it == looks.end()) {
    throw Error{U"ビネットの見た目 " + name + U" がない"};
  }
  return it->second;
}

VignetteConfig VignetteConfig::FromToml(const TOMLValue& toml) {
  VignetteConfig config;
  for (const auto& member : toml.tableView()) {
    config.looks[member.name] = ParseLook(member.value);
  }
  // 起動直後の見た目に使う
  if (!config.looks.contains(U"none")) {
    throw Error{U"ビネットの設定に none がない"};
  }
  return config;
}
