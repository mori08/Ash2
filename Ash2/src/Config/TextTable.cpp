#include "Config/TextTable.hpp"

#include "Config/TomlTable.hpp"

namespace {

/// @brief `ja` を持つテーブル1つを表に足す
void AddText(const TOMLValue& table, StringView source, TextSources& out) {
  const TomlTable t{table};
  auto id = t.get<String>(U"text_id");
  auto ja = t.get<String>(U"ja");
  if (!IsValidTextId(id)) {
    throw Error{U"text_id に使えない文字がある"};
  }
  if (out.contains(id)) {
    throw Error{U"text_id が重複している"};
  }
  out.emplace(
      std::move(id), SourcedText{.ja = std::move(ja), .source = String{source}}
  );
}

void Walk(const TOMLValue& value, StringView source, TextSources& out) {
  if (value.isTable()) {
    if (value.hasMember(U"ja")) {
      AddText(value, source, out);
    }
    for (const auto& member : value.tableView()) {
      Walk(member.value, source, out);
    }
  } else if (value.isTableArray()) {
    for (const auto& element : value.tableArrayView()) {
      Walk(element, source, out);
    }
  } else if (value.isArray()) {
    for (const auto& element : value.arrayView()) {
      Walk(element, source, out);
    }
  }
}

/// @brief 表のキーを昇順に並べて返す
template <class Table>
[[nodiscard]] Array<String> SortedKeys(const Table& table) {
  Array<String> keys;
  for (const auto& [key, value] : table) {
    keys << key;
  }
  keys.sort();
  return keys;
}

}  // namespace

void CollectTexts(const TOMLValue& toml, StringView source, TextSources& out) {
  Walk(toml, source, out);
}

EnglishTable ParseTranslationToml(const TOMLValue& toml) {
  EnglishTable result;
  for (const auto& member : toml.tableView()) {
    if (!IsValidTextId(member.name)) {
      throw Error{U"translation.toml の text_id に使えない文字がある"};
    }
    const TomlTable t{member.value};
    result.emplace(
        member.name,
        EnglishEntry{
            .ja = t.get<String>(U"ja"),
            .en = t.get<String>(U"en"),
        }
    );
  }
  return result;
}

TranslationReport CheckTranslations(
    const TextDictionary& japanese, const EnglishTable& english
) {
  TranslationReport report;
  for (const auto& id : SortedKeys(japanese)) {
    const auto entry = english.find(id);
    if (entry == english.end()) {
      report.missing << MissingText{.id = id, .ja = japanese.at(id)};
    } else if (entry->second.ja != japanese.at(id)) {
      report.stale << id;
    }
  }
  for (const auto& id : SortedKeys(english)) {
    if (!japanese.contains(id)) {
      report.unused << id;
    }
  }
  return report;
}

String FormatTranslationReport(const TranslationReport& report) {
  struct Section {
    StringView label;
    size_t count;
  };
  const std::array sections{
      Section{.label = U"missing", .count = report.missing.size()},
      Section{.label = U"stale", .count = report.stale.size()},
      Section{.label = U"unused", .count = report.unused.size()},
  };
  String result;
  for (const auto& [label, count] : sections) {
    result += U"{}: {}\n"_fmt(label, count);
  }
  result += U"\n[missing]\n";
  for (const auto& [id, ja] : report.missing) {
    result += U"{}  # {}\n"_fmt(id, ja);
  }
  result += U"\n[stale]\n";
  for (const auto& id : report.stale) {
    result += id + U"\n";
  }
  result += U"\n[unused]\n";
  for (const auto& id : report.unused) {
    result += id + U"\n";
  }
  return result;
}
