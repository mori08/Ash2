#include "TitleConfig.hpp"

#include "Config/TomlTable.hpp"

namespace {

/// @brief TOML のテーブルの配列を読む。キーがなければ空を返す
/// @throw Error キーがあるのにテーブルの配列でないとき
template <class T, class ParseFn>
[[nodiscard]] Array<T>
ParseTableArray(const TOMLValue& toml, StringView key, ParseFn parse) {
  const auto value = TomlMember(toml, key);
  if (value.isEmpty()) return {};
  if (!value.isTableArray()) {
    throw Error{U"タイトル設定の植物がテーブルの配列でない"};
  }
  Array<T> result;
  for (const auto& elementToml : value.tableArrayView()) {
    result.push_back(parse(elementToml));
  }
  return result;
}

[[nodiscard]] PlantStemConfig ParsePlantStem(const TOMLValue& toml) {
  const TomlTable t{toml};
  return PlantStemConfig{
      .dx = t.get<double>(U"dx"),
      .height = t.get<double>(U"height"),
  };
}

[[nodiscard]] PlantConfig ParsePlant(const TOMLValue& toml) {
  const TomlTable t{toml};
  const PlantConfig plant{
      .x = t.get<double>(U"x"),
      .period = t.get<double>(U"period"),
      .offset = t.get<double>(U"offset"),
  };
  // 揺れの角度を period で割るため、0 以下は許さない
  if (plant.period <= 0.0) {
    throw Error{U"植物の period が 0 以下"};
  }
  return plant;
}

/// @brief 0 より大きい必須の数値を読む
/// @throw Error キーの欠落・型違い、0 以下のとき
[[nodiscard]] double ParsePositive(
    const TomlTable& table, StringView tableName, StringView key
) {
  const auto value = table.get<double>(key);
  if (value <= 0.0) {
    throw Error{U"{}の {} が 0 以下"_fmt(tableName, key)};
  }
  return value;
}

/// @brief `<key>_min` と `<key>_max` から範囲を読む
/// @throw Error キーの欠落・型違い、0 以下、下限が上限を超えるとき
[[nodiscard]] ValueRange ParseRange(
    const TomlTable& table, StringView tableName, StringView key
) {
  const ValueRange range{
      .min = ParsePositive(table, tableName, U"{}_min"_fmt(key)),
      .max = ParsePositive(table, tableName, U"{}_max"_fmt(key)),
  };
  if (range.min > range.max) {
    throw Error{U"{}の {} の下限が上限を超えている"_fmt(tableName, key)};
  }
  return range;
}

[[nodiscard]] BubbleConfig ParseBubble(const TOMLValue& toml) {
  const TomlTable t{TomlMember(toml, U"bubble")};
  const BubbleConfig bubble{
      .color = t.get<ColorF>(U"color"),
      .interval = ParsePositive(t, U"泡", U"interval"),
      .intervalJitter = t.get<double>(U"interval_jitter"),
      .popMargin = t.get<double>(U"pop_margin"),
      .farScale = t.get<double>(U"far_scale"),
      .popAlpha = t.get<double>(U"pop_alpha"),
      .rise = ParsePositive(t, U"泡", U"rise"),
      .speed = ParsePositive(t, U"泡", U"speed"),
      .radius = ParsePositive(t, U"泡", U"radius"),
  };
  // 間隔が 0 以下になりうると、泡を出すループが終わらない
  if (bubble.intervalJitter < 0.0 || bubble.intervalJitter >= 1.0) {
    throw Error{U"泡の interval_jitter が 0 以上 1 未満でない"};
  }
  return bubble;
}

/// @param toml 波紋1つ分のテーブル
/// @param tableName エラーの文に使う名前
[[nodiscard]] RippleConfig ParseRipple(
    const TOMLValue& toml, StringView tableName
) {
  const TomlTable t{toml};
  return RippleConfig{
      .color = t.get<ColorF>(U"color"),
      .life = ParsePositive(t, tableName, U"life"),
      .startRadius = ParsePositive(t, tableName, U"start_radius"),
      .endRadius = ParsePositive(t, tableName, U"end_radius"),
      .aspect = ParsePositive(t, tableName, U"aspect"),
      .thickness = ParsePositive(t, tableName, U"thickness"),
      .farScale = t.get<double>(U"far_scale"),
  };
}

[[nodiscard]] SparkConfig ParseSpark(const TOMLValue& toml) {
  const TomlTable t{TomlMember(toml, U"spark")};
  return SparkConfig{
      .color = t.get<ColorF>(U"color"),
      .shadowColor = t.get<ColorF>(U"shadow_color"),
      .radius = ParsePositive(t, U"火の粉", U"radius"),
      .blur = ParsePositive(t, U"火の粉", U"blur"),
      .spread = ParsePositive(t, U"火の粉", U"spread"),
      .farScale = t.get<double>(U"far_scale"),
      .riseSpeed = ParseRange(t, U"火の粉", U"rise_speed"),
      .swayAmplitude = ParseRange(t, U"火の粉", U"sway_amplitude"),
      .swayPeriod = ParseRange(t, U"火の粉", U"sway_period"),
      .offscreenMargin = ParsePositive(t, U"火の粉", U"offscreen_margin"),
  };
}

[[nodiscard]] FocusUnderlineConfig ParseFocusUnderline(const TOMLValue& toml) {
  const TomlTable t{TomlMember(toml, U"focus_underline")};
  return FocusUnderlineConfig{
      .offsetY = t.get<double>(U"offset_y"),
      .halfWidth = ParsePositive(t, U"選択の下線", U"half_width"),
      .thickness = ParsePositive(t, U"選択の下線", U"thickness"),
      .growDuration = ParsePositive(t, U"選択の下線", U"grow_duration"),
      .color = t.get<ColorF>(U"color"),
  };
}

[[nodiscard]] FocusBurstConfig ParseFocusBurst(const TOMLValue& toml) {
  const TomlTable t{TomlMember(toml, U"focus_burst")};
  const FocusBurstConfig burst{
      .count = t.get<int32>(U"count"),
      .cooldown = ParsePositive(t, U"選択の泡", U"cooldown"),
      .offsetX = ParseRange(t, U"選択の泡", U"offset_x"),
      .popOffsetYMin = t.get<double>(U"pop_offset_y_min"),
      .popOffsetYMax = t.get<double>(U"pop_offset_y_max"),
      .rise = ParseRange(t, U"選択の泡", U"rise"),
      .speed = ParseRange(t, U"選択の泡", U"speed"),
      .radius = ParseRange(t, U"選択の泡", U"radius"),
  };
  if (burst.count < 0) {
    throw Error{U"選択の泡の count が負"};
  }
  // 縦のずれは負を含むため ParseRange を使えない
  if (burst.popOffsetYMin > burst.popOffsetYMax) {
    throw Error{U"選択の泡の pop_offset_y の下限が上限を超えている"};
  }
  return burst;
}

[[nodiscard]] DiveConfig ParseDive(const TOMLValue& toml) {
  const TomlTable t{TomlMember(toml, U"dive")};
  const DiveConfig dive{
      .color = t.get<ColorF>(U"color"),
      .x = t.get<double>(U"x"),
      .entryY = ParsePositive(t, U"落下", U"entry_y"),
      .fallSpeed = ParsePositive(t, U"落下", U"fall_speed"),
      .sinkSpeed = ParsePositive(t, U"落下", U"sink_speed"),
      .slowdownTime = ParsePositive(t, U"落下", U"slowdown_time"),
      .splashCount = t.get<int32>(U"splash_count"),
      // 0 以下だと、泡を出すループが終わらない
      .trailInterval = ParsePositive(t, U"落下", U"trail_interval"),
      .bodyHalfWidth = ParsePositive(t, U"落下", U"body_half_width"),
      .bodyHeight = ParsePositive(t, U"落下", U"body_height"),
      .popSpread = ParsePositive(t, U"落下", U"pop_spread"),
      .rise = ParseRange(t, U"落下", U"rise"),
      .speed = ParseRange(t, U"落下", U"speed"),
      .radius = ParseRange(t, U"落下", U"radius"),
      .sparkSplash = {
          .count = t.get<int32>(U"spark_count"),
          .speed = ParseRange(t, U"落下", U"spark_speed"),
          .angle = ParsePositive(t, U"落下", U"spark_angle"),
          .slowdownTime = ParsePositive(t, U"落下", U"spark_slowdown_time"),
          .size = ParseRange(t, U"落下", U"spark_size"),
      },
  };
  if (dive.splashCount < 0) {
    throw Error{U"落下の splash_count が負"};
  }
  if (dive.sparkSplash.count < 0) {
    throw Error{U"落下の spark_count が負"};
  }
  return dive;
}

}  // namespace

TitleConfig TitleConfig::FromToml(const TOMLValue& toml) {
  const TomlTable t{toml};
  return TitleConfig{
      .logoY = t.get<double>(U"logo_y"),
      .menuY = t.get<double>(U"menu_y"),
      .menuSpacing = t.get<double>(U"menu_spacing"),
      .menuFadeDuration = ParsePositive(t, U"メニュー", U"menu_fade_duration"),
      .buttonWidth = t.get<double>(U"button_width"),
      .buttonHeight = t.get<double>(U"button_height"),
      .backgroundColor = t.get<ColorF>(U"background_color"),
      .skyColor = t.get<ColorF>(U"sky_color"),
      .surfaceLineColor = t.get<ColorF>(U"surface_line_color"),
      .logoColor = t.get<ColorF>(U"logo_color"),
      .buttonNormalColor = t.get<ColorF>(U"button_normal_color"),
      .buttonFocusedColor = t.get<ColorF>(U"button_focused_color"),
      .startLabel = ReadTextKey(toml, U"start_label"),
      .quitLabel = ReadTextKey(toml, U"quit_label"),
      .surfaceY = t.get<double>(U"surface_y"),
      .surfaceLineWidth = t.get<double>(U"surface_line_width"),
      .plantColor = t.get<ColorF>(U"plant_color"),
      .plantStemWidth = t.get<double>(U"plant_stem_width"),
      .plantSpreadAmplitude = t.get<double>(U"plant_spread_amplitude"),
      .plantStems = ParseTableArray<PlantStemConfig>(
          toml, U"plant_stems", ParsePlantStem
      ),
      .plants = ParseTableArray<PlantConfig>(toml, U"plants", ParsePlant),
      .bubble = ParseBubble(toml),
      .ripple = ParseRipple(TomlMember(toml, U"ripple"), U"波紋"),
      .spark = ParseSpark(toml),
      .focusUnderline = ParseFocusUnderline(toml),
      .focusBurst = ParseFocusBurst(toml),
      .dive = ParseDive(toml),
      .diveRipple =
          ParseRipple(TomlMember(toml, U"dive_ripple"), U"着水の波紋"),
  };
}
