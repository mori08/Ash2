#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Config/TextTable.hpp"

namespace {

/// @brief 文字列から TOML を読む（引数の文字列は読み終えるまで生きていること）
TOMLReader ParseToml(std::string_view toml) {
  return TOMLReader{MemoryViewReader{toml.data(), toml.size()}};
}

/// @brief TOML を走査して原本の表を作る
TextSources Collect(std::string_view toml, StringView source = U"a.toml") {
  TextSources texts;
  CollectTexts(ParseToml(toml), source, texts);
  return texts;
}

}  // namespace

TEST_CASE("CollectTexts - finds texts at any depth") {
  const auto texts = Collect(
      "top = { text_id = \"top\", ja = \"一\" }\n"
      "[section]\n"
      "inner = { text_id = \"inner\", ja = \"二\" }\n"
      "[[items]]\n"
      "label = { text_id = \"item\", ja = \"三\" }\n"
  );
  REQUIRE(texts.size() == 3);
  REQUIRE(texts.at(U"top").ja == U"一");
  REQUIRE(texts.at(U"inner").ja == U"二");
  REQUIRE(texts.at(U"item").ja == U"三");
}

TEST_CASE("CollectTexts - records the source file") {
  const auto texts = Collect(
      "top = { text_id = \"top\", ja = \"一\" }\n", U"config/title.toml"
  );
  REQUIRE(texts.at(U"top").source == U"config/title.toml");
}

TEST_CASE("CollectTexts - ignores tables without ja") {
  const auto texts = Collect("[section]\nvalue = 1\n");
  REQUIRE(texts.empty());
}

TEST_CASE("CollectTexts - missing text_id throws") {
  REQUIRE_THROWS_AS((void)Collect("top = { ja = \"一\" }\n"), Error);
}

TEST_CASE("CollectTexts - non-string text_id throws") {
  REQUIRE_THROWS_AS(
      (void)Collect("top = { text_id = 1, ja = \"一\" }\n"), Error
  );
}

TEST_CASE("CollectTexts - non-string ja throws") {
  REQUIRE_THROWS_AS(
      (void)Collect("top = { text_id = \"top\", ja = 1 }\n"), Error
  );
}

TEST_CASE("CollectTexts - text_id with invalid characters throws") {
  REQUIRE_THROWS_AS(
      (void)Collect("top = { text_id = \"a b\", ja = \"一\" }\n"), Error
  );
}

TEST_CASE("CollectTexts - duplicate text_id in one file throws") {
  REQUIRE_THROWS_AS(
      (void)Collect(
          "a = { text_id = \"same\", ja = \"一\" }\n"
          "b = { text_id = \"same\", ja = \"二\" }\n"
      ),
      Error
  );
}

TEST_CASE("CollectTexts - duplicate text_id across files throws") {
  TextSources texts;
  CollectTexts(
      ParseToml("a = { text_id = \"same\", ja = \"一\" }\n"), U"a.toml", texts
  );
  REQUIRE_THROWS_AS(
      CollectTexts(
          ParseToml("b = { text_id = \"same\", ja = \"二\" }\n"), U"b.toml",
          texts
      ),
      Error
  );
}

TEST_CASE("ParseTranslationToml - reads ja and en and ignores other fields") {
  const auto table = ParseTranslationToml(ParseToml(
      "[start]\n"
      "ja = \"はじめる\"\n"
      "en = \"Start\"\n"
      "note = \"memo\"\n"
  ));
  REQUIRE(table.size() == 1);
  REQUIRE(table.at(U"start").ja == U"はじめる");
  REQUIRE(table.at(U"start").en == U"Start");
}

TEST_CASE("ParseTranslationToml - missing en throws") {
  REQUIRE_THROWS_AS(
      (void)ParseTranslationToml(ParseToml("[start]\nja = \"はじめる\"\n")),
      Error
  );
}

TEST_CASE("ParseTranslationToml - missing ja throws") {
  REQUIRE_THROWS_AS(
      (void)ParseTranslationToml(ParseToml("[start]\nen = \"Start\"\n")), Error
  );
}

TEST_CASE("CheckTranslations - clean when every text is translated") {
  const TextDictionary japanese{{U"start", U"はじめる"}};
  const EnglishTable english{
      {U"start", EnglishEntry{.ja = U"はじめる", .en = U"Start"}}
  };
  REQUIRE(CheckTranslations(japanese, english).isClean());
}

TEST_CASE("FormatTranslationReport - counts first, then ids per kind") {
  const TranslationReport report{
      .missing = {{.id = U"c", .ja = U"う"}, {.id = U"d", .ja = U"え"}},
      .stale = {U"b"},
      .unused = {}
  };
  REQUIRE(
      FormatTranslationReport(report) ==
      U"missing: 2\nstale: 1\nunused: 0\n"
      U"\n[missing]\nc  # う\nd  # え\n"
      U"\n[stale]\nb\n"
      U"\n[unused]\n"
  );
}

TEST_CASE("CheckTranslations - reports missing, stale and unused") {
  const TextDictionary japanese{
      {U"a", U"あ"}, {U"b", U"い"}, {U"c", U"う"}, {U"d", U"え"}
  };
  const EnglishTable english{
      {U"a", EnglishEntry{.ja = U"あ", .en = U"A"}},
      {U"b", EnglishEntry{.ja = U"古い", .en = U"B"}},
      {U"z", EnglishEntry{.ja = U"ん", .en = U"Z"}},
  };
  const auto report = CheckTranslations(japanese, english);
  REQUIRE(report.missing.size() == 2);
  REQUIRE(report.missing[0].id == U"c");
  REQUIRE(report.missing[0].ja == U"う");
  REQUIRE(report.missing[1].id == U"d");
  REQUIRE(report.missing[1].ja == U"え");
  REQUIRE(report.stale == Array<String>{U"b"});
  REQUIRE(report.unused == Array<String>{U"z"});
  REQUIRE_FALSE(report.isClean());
}

#endif
