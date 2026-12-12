#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Config/Language.hpp"

TEST_CASE("ParseLanguage - maps ja and en") {
  REQUIRE(ParseLanguage(U"ja") == Language::Japanese);
  REQUIRE(ParseLanguage(U"en") == Language::English);
}

TEST_CASE("ParseLanguage - unknown code throws") {
  REQUIRE_THROWS_AS((void)ParseLanguage(U"fr"), Error);
  REQUIRE_THROWS_AS((void)ParseLanguage(U""), Error);
  REQUIRE_THROWS_AS((void)ParseLanguage(U"JA"), Error);
}

#endif
