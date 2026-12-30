#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Config/TitleConfig.hpp"

namespace {

/// テーブル以外のトップレベルのキー
constexpr std::string_view kTopLevelToml =
    "logo_y = 160.0\n"
    "menu_y = 440.0\n"
    "menu_spacing = 60.0\n"
    "menu_fade_duration = 0.3\n"
    "button_width = 200.0\n"
    "button_height = 48.0\n"
    "background_color = \"#E0E0E0\"\n"
    "sky_color = \"#1F1F1F\"\n"
    "surface_line_color = \"#0F0F0F\"\n"
    "logo_color = \"#101010\"\n"
    "button_normal_color = \"#8C8C8C\"\n"
    "button_focused_color = \"#202020\"\n"
    "surface_y = 360.0\n"
    "surface_line_width = 1.5\n"
    "plant_color = \"#303030\"\n"
    "plant_stem_width = 3.0\n"
    "plant_spread_amplitude = 0.45\n"
    "start_label = { text_id = \"start\", ja = \"はじめる\" }\n"
    "quit_label = { text_id = \"quit\", ja = \"おわる\" }\n";

/// @brief [bubble] の各値の TOML 表記（既定は正常値。差分だけ上書きする）
struct BubbleToml {
  std::string interval = "1.75";
  std::string jitter = "0.5";
  std::string rise = "120.0";
  std::string speed = "25.0";
  std::string radius = "5.0";
};

/// @brief [bubble] テーブルの TOML を組み立てる
std::string MakeBubbleToml(const BubbleToml& v = {}) {
  return "[bubble]\n"
         "color = \"#404040\"\n"
         "interval = " +
         v.interval +
         "\n"
         "interval_jitter = " +
         v.jitter +
         "\n"
         "pop_margin = 5.0\n"
         "far_scale = 0.35\n"
         "pop_alpha = 0.8\n"
         "rise = " +
         v.rise + "\nspeed = " + v.speed + "\nradius = " + v.radius + "\n";
}

/// @brief [ripple] の各値の TOML 表記（既定は正常値。差分だけ上書きする）
struct RippleToml {
  std::string life = "3.6";
  std::string startRadius = "6.0";
  std::string endRadius = "80.0";
  std::string aspect = "0.3";
  std::string thickness = "2.0";
};

/// @brief [ripple] テーブルの TOML を組み立てる
std::string MakeRippleToml(const RippleToml& v = {}) {
  return "[ripple]\n"
         "color = \"#5A5A5A\"\n"
         "life = " +
         v.life + "\nstart_radius = " + v.startRadius +
         "\nend_radius = " + v.endRadius + "\naspect = " + v.aspect +
         "\nthickness = " + v.thickness + "\nfar_scale = 0.35\n";
}

/// @brief [spark] の各値の TOML 表記（既定は正常値。差分だけ上書きする）
struct SparkToml {
  std::string radius = "2.0";
  std::string blur = "10.0";
  std::string spread = "2.0";
  std::string riseSpeedMin = "25.0";
  std::string riseSpeedMax = "40.0";
  std::string swayAmplitudeMin = "8.0";
  std::string swayAmplitudeMax = "16.0";
  std::string swayPeriodMin = "4.5";
  std::string swayPeriodMax = "7.0";
  std::string offscreenMargin = "20.0";
};

/// @brief [spark] テーブルの TOML を組み立てる
std::string MakeSparkToml(const SparkToml& v = {}) {
  return "[spark]\n"
         "color = \"#FFFFFF\"\n"
         "shadow_color = \"#FF400D\"\n"
         "radius = " +
         v.radius + "\nblur = " + v.blur + "\nspread = " + v.spread +
         "\nfar_scale = 0.35\nrise_speed_min = " + v.riseSpeedMin +
         "\nrise_speed_max = " + v.riseSpeedMax + "\nsway_amplitude_min = " +
         v.swayAmplitudeMin + "\nsway_amplitude_max = " + v.swayAmplitudeMax +
         "\nsway_period_min = " + v.swayPeriodMin + "\nsway_period_max = " +
         v.swayPeriodMax + "\noffscreen_margin = " + v.offscreenMargin + "\n";
}

/// @brief [focus_underline] [focus_burst] テーブルの TOML（正常値）
std::string MakeFocusToml() {
  return "[focus_underline]\n"
         "offset_y = 20.0\n"
         "half_width = 70.0\n"
         "thickness = 2.0\n"
         "grow_duration = 0.25\n"
         "color = \"#1F1F1F\"\n"
         "[focus_burst]\n"
         "count = 8\n"
         "cooldown = 0.5\n"
         "offset_x_min = 70.0\n"
         "offset_x_max = 120.0\n"
         "pop_offset_y_min = -8.0\n"
         "pop_offset_y_max = 16.0\n"
         "rise_min = 15.0\n"
         "rise_max = 60.0\n"
         "speed_min = 35.0\n"
         "speed_max = 75.0\n"
         "radius_min = 2.5\n"
         "radius_max = 5.5\n";
}

/// @brief [dive] の各値の TOML 表記（既定は正常値。差分だけ上書きする）
struct DiveToml {
  std::string fallSpeed = "240.0";
  std::string sinkSpeed = "80.0";
  std::string slowdownTime = "0.3";
  std::string splashCount = "20";
  std::string trailInterval = "0.08";
  std::string bodyHalfWidth = "30.0";
  std::string bodyHeight = "28.0";
  std::string riseMin = "60.0";
  std::string popSpread = "8.0";
  std::string sparkCount = "5";
  std::string sparkAngle = "45.0";
  std::string sparkSlowdownTime = "0.2";
};

/// @brief [dive] テーブルの TOML を組み立てる
std::string MakeDiveToml(const DiveToml& v = {}) {
  return "[dive]\n"
         "color = \"#000000\"\n"
         "x = 955.0\n"
         "entry_y = 500.0\n"
         "fall_speed = " +
         v.fallSpeed + "\nsink_speed = " + v.sinkSpeed + "\nslowdown_time = " +
         v.slowdownTime + "\nsplash_count = " + v.splashCount +
         "\ntrail_interval = " + v.trailInterval + "\nbody_half_width = " +
         v.bodyHalfWidth + "\nbody_height = " + v.bodyHeight +
         "\npop_spread = " + v.popSpread + "\nrise_min = " + v.riseMin +
         "\nrise_max = 180.0\n"
         "speed_min = 100.0\n"
         "speed_max = 220.0\n"
         "radius_min = 7.0\n"
         "radius_max = 15.0\n"
         "spark_count = " +
         v.sparkCount + "\nspark_angle = " + v.sparkAngle +
         "\nspark_slowdown_time = " + v.sparkSlowdownTime +
         "\nspark_speed_min = 100.0\n"
         "spark_speed_max = 200.0\n"
         "spark_size_min = 1.0\n"
         "spark_size_max = 2.0\n"
         "[dive_ripple]\n"
         "color = \"#1A1B1C\"\n"
         "life = 2.5\n"
         "start_radius = 40.0\n"
         "end_radius = 330.0\n"
         "aspect = 0.25\n"
         "thickness = 4.0\n"
         "far_scale = 0.45\n";
}

/// @brief トップレベルのキーに続けて [bubble] [ripple] [spark] と focus
/// 系を置いた TOML を読む
TitleConfig ParseWithBubble(
    const BubbleToml& bubble = {}, const RippleToml& ripple = {},
    const SparkToml& spark = {}
) {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml(bubble) +
      MakeRippleToml(ripple) + MakeSparkToml(spark) + MakeFocusToml() +
      MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  return TitleConfig::FromToml(reader);
}

}  // namespace

TEST_CASE("TitleConfig::FromToml - parses all fields correctly") {
  constexpr std::string_view kToml =
      "logo_y = 160.0\n"
      "menu_y = 440.0\n"
      "menu_spacing = 60.0\n"
      "menu_fade_duration = 0.3\n"
      "button_width = 200.0\n"
      "button_height = 48.0\n"
      "background_color = \"#E0E0E0\"\n"
      "sky_color = \"#1F1F1F\"\n"
      "surface_line_color = \"#0F0F0F\"\n"
      "logo_color = \"#101010\"\n"
      "button_normal_color = \"#8C8C8C\"\n"
      "button_focused_color = \"#202020\"\n"
      "surface_y = 360.0\n"
      "surface_line_width = 1.5\n"
      "plant_color = \"#303030\"\n"
      "plant_stem_width = 3.0\n"
      "plant_spread_amplitude = 0.45\n"
      "start_label = { text_id = \"start\", ja = \"はじめる\" }\n"
      "quit_label = { text_id = \"quit\", ja = \"おわる\" }\n"
      "[[plant_stems]]\n"
      "dx = -9.0\n"
      "height = 36.0\n"
      "[[plant_stems]]\n"
      "dx = 9.0\n"
      "height = 28.0\n"
      "[[plants]]\n"
      "x = 90.0\n"
      "period = 8.0\n"
      "offset = 0.25\n"
      "[bubble]\n"
      "color = \"#404040\"\n"
      "interval = 1.75\n"
      "interval_jitter = 0.5\n"
      "pop_margin = 5.0\n"
      "far_scale = 0.35\n"
      "pop_alpha = 0.8\n"
      "rise = 120.0\n"
      "speed = 25.0\n"
      "radius = 5.0\n"
      "[ripple]\n"
      "color = \"#5A5A5A\"\n"
      "life = 3.6\n"
      "start_radius = 6.0\n"
      "end_radius = 80.0\n"
      "aspect = 0.3\n"
      "thickness = 2.0\n"
      "far_scale = 0.35\n"
      "[spark]\n"
      "color = \"#FFFFFF\"\n"
      "shadow_color = \"#FF400D\"\n"
      "radius = 2.0\n"
      "blur = 10.0\n"
      "spread = 2.0\n"
      "far_scale = 0.35\n"
      "rise_speed_min = 25.0\n"
      "rise_speed_max = 40.0\n"
      "sway_amplitude_min = 8.0\n"
      "sway_amplitude_max = 16.0\n"
      "sway_period_min = 4.5\n"
      "sway_period_max = 7.0\n"
      "offscreen_margin = 20.0\n"
      "[focus_underline]\n"
      "offset_y = 20.0\n"
      "half_width = 70.0\n"
      "thickness = 2.0\n"
      "grow_duration = 0.25\n"
      "color = \"#1F1F1F\"\n"
      "[focus_burst]\n"
      "count = 8\n"
      "cooldown = 0.5\n"
      "offset_x_min = 70.0\n"
      "offset_x_max = 120.0\n"
      "pop_offset_y_min = -8.0\n"
      "pop_offset_y_max = 16.0\n"
      "rise_min = 15.0\n"
      "rise_max = 60.0\n"
      "speed_min = 35.0\n"
      "speed_max = 75.0\n"
      "radius_min = 2.5\n"
      "radius_max = 5.5\n"
      "[dive]\n"
      "color = \"#0A0B0C\"\n"
      "x = 955.0\n"
      "entry_y = 500.0\n"
      "fall_speed = 240.0\n"
      "sink_speed = 80.0\n"
      "slowdown_time = 0.3\n"
      "splash_count = 20\n"
      "trail_interval = 0.08\n"
      "body_half_width = 30.0\n"
      "body_height = 28.0\n"
      "pop_spread = 8.0\n"
      "rise_min = 60.0\n"
      "rise_max = 180.0\n"
      "speed_min = 100.0\n"
      "speed_max = 220.0\n"
      "radius_min = 7.0\n"
      "radius_max = 15.0\n"
      "spark_count = 5\n"
      "spark_speed_min = 100.0\n"
      "spark_speed_max = 200.0\n"
      "spark_angle = 45.0\n"
      "spark_slowdown_time = 0.2\n"
      "spark_size_min = 1.0\n"
      "spark_size_max = 2.0\n"
      "[dive_ripple]\n"
      "color = \"#1A1B1C\"\n"
      "life = 2.5\n"
      "start_radius = 40.0\n"
      "end_radius = 330.0\n"
      "aspect = 0.25\n"
      "thickness = 4.0\n"
      "far_scale = 0.45\n";
  const TOMLReader reader{MemoryViewReader{kToml.data(), kToml.size()}};
  const auto cfg = TitleConfig::FromToml(reader);
  REQUIRE(cfg.logoY == 160.0);
  REQUIRE(cfg.menuY == 440.0);
  REQUIRE(cfg.menuSpacing == 60.0);
  REQUIRE(cfg.menuFadeDuration == 0.3);
  REQUIRE(cfg.buttonWidth == 200.0);
  REQUIRE(cfg.buttonHeight == 48.0);
  REQUIRE(cfg.backgroundColor == ColorF{Color{0xE0, 0xE0, 0xE0}});
  REQUIRE(cfg.skyColor == ColorF{Color{0x1F, 0x1F, 0x1F}});
  REQUIRE(cfg.surfaceLineColor == ColorF{Color{0x0F, 0x0F, 0x0F}});
  REQUIRE(cfg.logoColor == ColorF{Color{0x10, 0x10, 0x10}});
  REQUIRE(cfg.buttonNormalColor == ColorF{Color{0x8C, 0x8C, 0x8C}});
  REQUIRE(cfg.buttonFocusedColor == ColorF{Color{0x20, 0x20, 0x20}});
  REQUIRE(cfg.startLabel == TextKey{.id = U"start"});
  REQUIRE(cfg.quitLabel == TextKey{.id = U"quit"});
  REQUIRE(cfg.surfaceY == 360.0);
  REQUIRE(cfg.surfaceLineWidth == 1.5);
  REQUIRE(cfg.plantColor == ColorF{Color{0x30, 0x30, 0x30}});
  REQUIRE(cfg.plantStemWidth == 3.0);
  REQUIRE(cfg.plantSpreadAmplitude == 0.45);
  REQUIRE(cfg.plantStems.size() == 2);
  REQUIRE(cfg.plantStems[0].dx == -9.0);
  REQUIRE(cfg.plantStems[0].height == 36.0);
  REQUIRE(cfg.plantStems[1].dx == 9.0);
  REQUIRE(cfg.plantStems[1].height == 28.0);
  REQUIRE(cfg.plants.size() == 1);
  REQUIRE(cfg.plants[0].x == 90.0);
  REQUIRE(cfg.plants[0].period == 8.0);
  REQUIRE(cfg.plants[0].offset == 0.25);
  REQUIRE(cfg.bubble.color == ColorF{Color{0x40, 0x40, 0x40}});
  REQUIRE(cfg.bubble.interval == 1.75);
  REQUIRE(cfg.bubble.intervalJitter == 0.5);
  REQUIRE(cfg.bubble.popMargin == 5.0);
  REQUIRE(cfg.bubble.farScale == 0.35);
  REQUIRE(cfg.bubble.popAlpha == 0.8);
  REQUIRE(cfg.bubble.rise == 120.0);
  REQUIRE(cfg.bubble.speed == 25.0);
  REQUIRE(cfg.bubble.radius == 5.0);
  REQUIRE(cfg.ripple.color == ColorF{Color{0x5A, 0x5A, 0x5A}});
  REQUIRE(cfg.ripple.life == 3.6);
  REQUIRE(cfg.ripple.startRadius == 6.0);
  REQUIRE(cfg.ripple.endRadius == 80.0);
  REQUIRE(cfg.ripple.aspect == 0.3);
  REQUIRE(cfg.ripple.thickness == 2.0);
  REQUIRE(cfg.ripple.farScale == 0.35);
  REQUIRE(cfg.spark.color == ColorF{Color{0xFF, 0xFF, 0xFF}});
  REQUIRE(cfg.spark.shadowColor == ColorF{Color{0xFF, 0x40, 0x0D}});
  REQUIRE(cfg.spark.radius == 2.0);
  REQUIRE(cfg.spark.blur == 10.0);
  REQUIRE(cfg.spark.spread == 2.0);
  REQUIRE(cfg.spark.farScale == 0.35);
  REQUIRE(cfg.spark.riseSpeed.min == 25.0);
  REQUIRE(cfg.spark.riseSpeed.max == 40.0);
  REQUIRE(cfg.spark.swayAmplitude.min == 8.0);
  REQUIRE(cfg.spark.swayAmplitude.max == 16.0);
  REQUIRE(cfg.spark.swayPeriod.min == 4.5);
  REQUIRE(cfg.spark.swayPeriod.max == 7.0);
  REQUIRE(cfg.spark.offscreenMargin == 20.0);
  REQUIRE(cfg.focusUnderline.offsetY == 20.0);
  REQUIRE(cfg.focusUnderline.halfWidth == 70.0);
  REQUIRE(cfg.focusUnderline.thickness == 2.0);
  REQUIRE(cfg.focusUnderline.growDuration == 0.25);
  REQUIRE(cfg.focusUnderline.color == ColorF{Color{0x1F, 0x1F, 0x1F}});
  REQUIRE(cfg.focusBurst.count == 8);
  REQUIRE(cfg.focusBurst.cooldown == 0.5);
  REQUIRE(cfg.focusBurst.offsetX.min == 70.0);
  REQUIRE(cfg.focusBurst.offsetX.max == 120.0);
  REQUIRE(cfg.focusBurst.popOffsetYMin == -8.0);
  REQUIRE(cfg.focusBurst.popOffsetYMax == 16.0);
  REQUIRE(cfg.focusBurst.rise.min == 15.0);
  REQUIRE(cfg.focusBurst.rise.max == 60.0);
  REQUIRE(cfg.focusBurst.speed.min == 35.0);
  REQUIRE(cfg.focusBurst.speed.max == 75.0);
  REQUIRE(cfg.focusBurst.radius.min == 2.5);
  REQUIRE(cfg.focusBurst.radius.max == 5.5);
  REQUIRE(cfg.dive.color == ColorF{Color{0x0A, 0x0B, 0x0C}});
  REQUIRE(cfg.dive.x == 955.0);
  REQUIRE(cfg.dive.entryY == 500.0);
  REQUIRE(cfg.dive.fallSpeed == 240.0);
  REQUIRE(cfg.dive.sinkSpeed == 80.0);
  REQUIRE(cfg.dive.slowdownTime == 0.3);
  REQUIRE(cfg.dive.splashCount == 20);
  REQUIRE(cfg.dive.trailInterval == 0.08);
  REQUIRE(cfg.dive.bodyHalfWidth == 30.0);
  REQUIRE(cfg.dive.bodyHeight == 28.0);
  REQUIRE(cfg.dive.popSpread == 8.0);
  REQUIRE(cfg.dive.rise.min == 60.0);
  REQUIRE(cfg.dive.rise.max == 180.0);
  REQUIRE(cfg.dive.speed.min == 100.0);
  REQUIRE(cfg.dive.speed.max == 220.0);
  REQUIRE(cfg.dive.radius.min == 7.0);
  REQUIRE(cfg.dive.radius.max == 15.0);
  REQUIRE(cfg.dive.sparkSplash.count == 5);
  REQUIRE(cfg.dive.sparkSplash.speed.min == 100.0);
  REQUIRE(cfg.dive.sparkSplash.speed.max == 200.0);
  REQUIRE(cfg.dive.sparkSplash.angle == 45.0);
  REQUIRE(cfg.dive.sparkSplash.slowdownTime == 0.2);
  REQUIRE(cfg.dive.sparkSplash.size.min == 1.0);
  REQUIRE(cfg.dive.sparkSplash.size.max == 2.0);
  REQUIRE(cfg.diveRipple.color == ColorF{Color{0x1A, 0x1B, 0x1C}});
  REQUIRE(cfg.diveRipple.life == 2.5);
  REQUIRE(cfg.diveRipple.startRadius == 40.0);
  REQUIRE(cfg.diveRipple.endRadius == 330.0);
  REQUIRE(cfg.diveRipple.aspect == 0.25);
  REQUIRE(cfg.diveRipple.thickness == 4.0);
  REQUIRE(cfg.diveRipple.farScale == 0.45);
}

TEST_CASE("TitleConfig::FromToml - plant arrays may be omitted") {
  const auto cfg = ParseWithBubble();
  REQUIRE(cfg.plantStems.isEmpty());
  REQUIRE(cfg.plants.isEmpty());
}

TEST_CASE("TitleConfig::FromToml - plant period of zero throws") {
  const std::string toml =
      std::string{kTopLevelToml} +
      "[[plants]]\n"
      "x = 90.0\n"
      "period = 0.0\n"
      "offset = 0.25\n" +
      MakeBubbleToml() + MakeRippleToml() + MakeSparkToml() + MakeFocusToml() +
      MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing bubble table throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeRippleToml() + MakeSparkToml() +
      MakeFocusToml() + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing ripple table throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeSparkToml() +
      MakeFocusToml() + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing ripple key throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeSparkToml() +
      MakeFocusToml() + MakeDiveToml() +
      "[ripple]\n"
      "color = \"#5A5A5A\"\n";
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - non-positive ripple value throws") {
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {.life = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {.startRadius = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {.endRadius = "-1.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {.aspect = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {.thickness = "0.0"}), Error);
}

TEST_CASE("TitleConfig::FromToml - missing spark table throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeFocusToml() + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing spark key throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeFocusToml() + MakeDiveToml() +
      "[spark]\n"
      "color = \"#FFFFFF\"\n";
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - non-positive spark value throws") {
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {}, {.radius = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {}, {.blur = "-1.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({}, {}, {.spread = "0.0"}), Error);
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.riseSpeedMin = "0.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.riseSpeedMax = "-1.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.swayAmplitudeMin = "0.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.swayAmplitudeMax = "-1.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.swayPeriodMin = "0.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.swayPeriodMax = "-1.0"}), Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble({}, {}, {.offscreenMargin = "0.0"}), Error
  );
}

TEST_CASE("TitleConfig::FromToml - spark range with min above max throws") {
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble(
          {}, {}, {.riseSpeedMin = "50.0", .riseSpeedMax = "40.0"}
      ),
      Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble(
          {}, {}, {.swayAmplitudeMin = "20.0", .swayAmplitudeMax = "16.0"}
      ),
      Error
  );
  REQUIRE_THROWS_AS(
      (void)ParseWithBubble(
          {}, {}, {.swayPeriodMin = "8.0", .swayPeriodMax = "7.0"}
      ),
      Error
  );
}

TEST_CASE("TitleConfig::FromToml - spark range may have equal min and max") {
  const auto cfg =
      ParseWithBubble({}, {}, {.riseSpeedMin = "30.0", .riseSpeedMax = "30.0"});
  REQUIRE(cfg.spark.riseSpeed.min == 30.0);
  REQUIRE(cfg.spark.riseSpeed.max == 30.0);
}

TEST_CASE("TitleConfig::FromToml - missing bubble key throws") {
  const std::string toml =
      std::string{kTopLevelToml} +
      "[bubble]\n"
      "color = \"#404040\"\n";
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - non-positive bubble value throws") {
  REQUIRE_THROWS_AS((void)ParseWithBubble({.interval = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({.interval = "-1.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({.rise = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({.speed = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({.radius = "0.0"}), Error);
}

TEST_CASE("TitleConfig::FromToml - bubble jitter out of range throws") {
  REQUIRE_THROWS_AS((void)ParseWithBubble({.jitter = "1.0"}), Error);
  REQUIRE_THROWS_AS((void)ParseWithBubble({.jitter = "-0.1"}), Error);
}

TEST_CASE("TitleConfig::FromToml - missing focus tables throw") {
  const std::string base =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{base.data(), base.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - focus burst min above max throws") {
  std::string focus = MakeFocusToml();
  focus.replace(
      focus.find("pop_offset_y_min = -8.0"), 23, "pop_offset_y_min = 20.0"
  );
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + focus + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - focus burst non-positive cooldown throws") {
  std::string focus = MakeFocusToml();
  focus.replace(focus.find("cooldown = 0.5"), 14, "cooldown = 0.0");
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + focus + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - focus burst offset_x min above max throws") {
  std::string focus = MakeFocusToml();
  focus.replace(focus.find("offset_x_min = 70.0"), 19, "offset_x_min = 200.0");
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + focus + MakeDiveToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing dive table throws") {
  const std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + MakeFocusToml();
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - invalid dive value throws") {
  const auto parse = [](const DiveToml& dive) {
    const std::string toml =
        std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
        MakeSparkToml() + MakeFocusToml() + MakeDiveToml(dive);
    const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
    return TitleConfig::FromToml(reader);
  };
  REQUIRE_THROWS_AS((void)parse({.fallSpeed = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.sinkSpeed = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.slowdownTime = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.splashCount = "-1"}), Error);
  REQUIRE_THROWS_AS((void)parse({.trailInterval = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.bodyHalfWidth = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.bodyHeight = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.popSpread = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.riseMin = "200.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.sparkCount = "-1"}), Error);
  REQUIRE_THROWS_AS((void)parse({.sparkAngle = "0.0"}), Error);
  REQUIRE_THROWS_AS((void)parse({.sparkSlowdownTime = "0.0"}), Error);
}

TEST_CASE("TitleConfig::FromToml - label without text_id throws") {
  std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + MakeFocusToml() + MakeDiveToml();
  constexpr std::string_view kTextId = "text_id = \"start\", ";
  toml.erase(toml.find(kTextId), kTextId.size());
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - label text_id with invalid char throws") {
  std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + MakeFocusToml() + MakeDiveToml();
  toml.replace(toml.find("\"start\""), 7, "\"sta rt\"");
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - menu fade duration of zero throws") {
  std::string toml =
      std::string{kTopLevelToml} + MakeBubbleToml() + MakeRippleToml() +
      MakeSparkToml() + MakeFocusToml() + MakeDiveToml();
  constexpr std::string_view kDuration = "menu_fade_duration = 0.3";
  toml.replace(
      toml.find(kDuration), kDuration.size(), "menu_fade_duration = 0.0"
  );
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing logo_y throws") {
  constexpr std::string_view kToml =
      "menu_y = 440.0\n"
      "menu_spacing = 60.0\n"
      "button_width = 200.0\n"
      "button_height = 48.0\n";
  const TOMLReader reader{MemoryViewReader{kToml.data(), kToml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

TEST_CASE("TitleConfig::FromToml - missing menu key throws") {
  constexpr std::string_view kToml = "logo_y = 160.0\n";
  const TOMLReader reader{MemoryViewReader{kToml.data(), kToml.size()}};
  REQUIRE_THROWS_AS((void)TitleConfig::FromToml(reader), Error);
}

#endif
