#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Config/TextCatalog.hpp"

namespace {

TextCatalog MakeCatalog(Language language) {
  return TextCatalog{
      TextDictionary{{U"start", U"はじめる"}, {U"quit", U"おわる"}},
      // quit は未訳
      TextDictionary{{U"start", U"Start"}}, language
  };
}

}  // namespace

TEST_CASE("TextCatalog::text - returns the Japanese text in Japanese") {
  const auto catalog = MakeCatalog(Language::Japanese);
  REQUIRE(catalog.text(TextKey{.id = U"start"}).str() == U"はじめる");
}

TEST_CASE("TextCatalog::text - returns the English text in English") {
  const auto catalog = MakeCatalog(Language::English);
  REQUIRE(catalog.text(TextKey{.id = U"start"}).str() == U"Start");
}

TEST_CASE(
    "TextCatalog::text - untranslated text shows its text_id in English"
) {
  const auto catalog = MakeCatalog(Language::English);
  REQUIRE(catalog.text(TextKey{.id = U"quit"}).str() == U"quit");
}

TEST_CASE("TextCatalog::text - untranslated text stays Japanese in Japanese") {
  const auto catalog = MakeCatalog(Language::Japanese);
  REQUIRE(catalog.text(TextKey{.id = U"quit"}).str() == U"おわる");
}

TEST_CASE("TextCatalog::text - unknown key throws") {
  const auto catalog = MakeCatalog(Language::Japanese);
  REQUIRE_THROWS_AS((void)catalog.text(TextKey{.id = U"nothing"}), Error);
}

TEST_CASE("TextCatalog::require - throws only for unknown keys") {
  const auto catalog = MakeCatalog(Language::English);
  REQUIRE_NOTHROW(catalog.require(TextKey{.id = U"quit"}));
  REQUIRE_THROWS_AS(catalog.require(TextKey{.id = U"nothing"}), Error);
}

#endif
