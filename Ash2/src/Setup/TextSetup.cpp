#include "Setup/TextSetup.hpp"

#include "Config/TomlTable.hpp"
#include "Setup/Asset.hpp"

namespace {

/// @brief 原本の表から辞書を作る
[[nodiscard]] TextDictionary ToDictionary(const TextSources& texts) {
  TextDictionary result;
  for (const auto& [id, text] : texts) {
    result.emplace(id, text.ja);
  }
  return result;
}

/// @brief 英訳の表から英語の辞書を作る
[[nodiscard]] TextDictionary ToDictionary(const EnglishTable& english) {
  TextDictionary result;
  for (const auto& [id, entry] : english) {
    result.emplace(id, entry.en);
  }
  return result;
}

}  // namespace

TextSources CollectConfigTexts() {
  constexpr StringView kConfigDir = U"assets/config/";
  constexpr StringView kAssetsDir = U"assets/";
  TextSources texts;
  for (const auto& path : GetAssetList()) {
    if (FileSystem::Extension(path) != U"toml") continue;
    if (!path.starts_with(kConfigDir)) continue;
    // 出どころは assets/ を除いた表記にする
    CollectTexts(OpenToml(path), path.substr(kAssetsDir.size()), texts);
  }
  return texts;
}

TextCatalog LoadTextCatalog() {
  const auto japanese = ToDictionary(CollectConfigTexts());
  const auto english = ParseTranslationToml(OpenToml(kTranslationTomlPath));

  const TomlTable text{OpenToml(kTextTomlPath)};
  const auto language = ParseLanguage(text.get<String>(U"default_language"));
  return TextCatalog{japanese, ToDictionary(english), language};
}
