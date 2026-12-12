#include "Config/TextCatalog.hpp"

TextCatalog::TextCatalog(
    TextDictionary japanese, TextDictionary english, Language language
)
    : m_japanese{std::move(japanese)},
      m_english{std::move(english)},
      m_language{language} {}

LocalizedText TextCatalog::text(const TextKey& key) const {
  const auto japanese = m_japanese.find(key.id);
  if (japanese == m_japanese.end()) {
    throw Error{U"text_id が辞書にない"};
  }
  if (m_language == Language::English) {
    if (const auto english = m_english.find(key.id);
        english != m_english.end()) {
      return LocalizedText{english->second};
    }
    // 訳がなければ text_id をそのまま出す
    return LocalizedText{key.id};
  }
  return LocalizedText{japanese->second};
}

void TextCatalog::require(const TextKey& key) const {
  if (!m_japanese.contains(key.id)) {
    throw Error{U"text_id が辞書にない"};
  }
}
