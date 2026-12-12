#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Config/TextKey.hpp"

namespace {

/// @brief 文字列から TOML を読む
TOMLReader ParseToml(std::string_view toml) {
  return TOMLReader{MemoryViewReader{toml.data(), toml.size()}};
}

}  // namespace

TEST_CASE("IsValidTextId - accepts bare TOML key characters") {
  REQUIRE(IsValidTextId(U"start"));
  REQUIRE(IsValidTextId(U"Title_Start-2"));
}

TEST_CASE("IsValidTextId - rejects empty and other characters") {
  REQUIRE_FALSE(IsValidTextId(U""));
  REQUIRE_FALSE(IsValidTextId(U"a b"));
  REQUIRE_FALSE(IsValidTextId(U"a.b"));
  REQUIRE_FALSE(IsValidTextId(U"a\"b"));
  REQUIRE_FALSE(IsValidTextId(U"はじめる"));
}

TEST_CASE("ReadTextKey - reads text_id of the named table") {
  const auto toml = ParseToml("label = { text_id = \"start\", ja = \"文\" }\n");
  REQUIRE(ReadTextKey(toml, U"label") == TextKey{.id = U"start"});
}

TEST_CASE("ReadTextKey - missing table throws") {
  const auto toml = ParseToml("other = 1\n");
  REQUIRE_THROWS_AS((void)ReadTextKey(toml, U"label"), Error);
}

TEST_CASE("ReadTextKey - missing text_id throws") {
  const auto toml = ParseToml("label = { ja = \"文\" }\n");
  REQUIRE_THROWS_AS((void)ReadTextKey(toml, U"label"), Error);
}

TEST_CASE("ReadTextKey - missing ja throws") {
  const auto toml = ParseToml("label = { text_id = \"start\" }\n");
  REQUIRE_THROWS_AS((void)ReadTextKey(toml, U"label"), Error);
}

TEST_CASE("ReadTextKey - text_id with invalid characters throws") {
  const auto toml = ParseToml("label = { text_id = \"a b\", ja = \"文\" }\n");
  REQUIRE_THROWS_AS((void)ReadTextKey(toml, U"label"), Error);
}

#endif
