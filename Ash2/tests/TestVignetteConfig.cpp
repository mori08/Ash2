#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <string>

#include "Config/VignetteConfig.hpp"

namespace {
constexpr std::string_view kNoneToml =
    "[none]\n"
    "width = 100.0\n"
    "height = 50.0\n"
    "blur = 10.0\n"
    "strength = 0.0\n"
    "sway_amplitude = 0.0\n"
    "sway_period = 1.0\n";

constexpr std::string_view kTitleToml =
    "[title]\n"
    "width = 1800.0\n"
    "height = 1000.0\n"
    "blur = 280.0\n"
    "strength = 0.3\n"
    "sway_amplitude = 30.0\n"
    "sway_period = 6.0\n";

/// @brief TOML 文字列からビネットの設定を読む
[[nodiscard]] VignetteConfig Parse(const std::string& toml) {
  const TOMLReader reader{MemoryViewReader{toml.data(), toml.size()}};
  return VignetteConfig::FromToml(reader);
}

/// @brief none の1項目だけを差し替えた TOML を読む
/// @param line 差し替える行（例: `width = 0.0`）
[[nodiscard]] VignetteConfig ParseWith(const std::string& line) {
  std::string toml{kNoneToml};
  const auto key = line.substr(0, line.find('=') + 1);
  const auto begin = toml.find(key);
  toml.replace(begin, toml.find('\n', begin) - begin, line);
  return Parse(toml);
}
}  // namespace

TEST_CASE("VignetteConfig::FromToml - parses all fields of named looks") {
  const auto config = Parse(std::string{kTitleToml} + std::string{kNoneToml});
  const auto& title = config.look(U"title");
  REQUIRE(title.width == 1800.0);
  REQUIRE(title.height == 1000.0);
  REQUIRE(title.blur == 280.0);
  REQUIRE(title.strength == 0.3);
  REQUIRE(title.swayAmplitude == 30.0);
  REQUIRE(title.swayPeriod == 6.0);
}

TEST_CASE("VignetteConfig::FromToml - missing required key throws") {
  const std::string toml =
      "[none]\n"
      "width = 100.0\n"
      "height = 50.0\n"
      "blur = 10.0\n"
      "strength = 0.0\n"
      "sway_amplitude = 0.0\n";
  REQUIRE_THROWS_AS((void)Parse(toml), Error);
}

TEST_CASE("VignetteConfig::FromToml - missing none throws") {
  REQUIRE_THROWS_AS((void)Parse(std::string{kTitleToml}), Error);
}

TEST_CASE("VignetteConfig::FromToml - out of range value throws") {
  REQUIRE_THROWS_AS((void)ParseWith("width = 0.0"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("height = -1.0"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("blur = 0.0"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("strength = -0.1"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("strength = 1.1"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("sway_amplitude = -1.0"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("sway_amplitude = 100.0"), Error);
  REQUIRE_THROWS_AS((void)ParseWith("sway_period = 0.0"), Error);
}

TEST_CASE("VignetteConfig::FromToml - boundary values are accepted") {
  REQUIRE_NOTHROW((void)ParseWith("height = 0.0"));
  REQUIRE_NOTHROW((void)ParseWith("strength = 1.0"));
}

TEST_CASE("VignetteConfig::look - unknown name throws") {
  const auto config = Parse(std::string{kNoneToml});
  REQUIRE_THROWS_AS((void)config.look(U"unknown"), Error);
}

#endif
