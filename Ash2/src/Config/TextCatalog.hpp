#pragma once
#include <Siv3D.hpp>

#include "Config/Language.hpp"
#include "Config/LocalizedText.hpp"
#include "Config/TextKey.hpp"

/// `text_id` から文への辞書
using TextDictionary = HashTable<String, String>;

/// @brief 日英の辞書と現在の言語を持ち、キーから `LocalizedText` を作る
class TextCatalog {
 public:
  /// @param japanese 原本（日本語）。すべての `text_id` を含む
  /// @param english 英訳。訳のない `text_id` は含まなくてよい
  TextCatalog(
      TextDictionary japanese, TextDictionary english, Language language
  );

  /// @brief 現在の言語の文を返す
  ///
  /// 英語で訳がないときは `text_id` をそのまま返す。
  /// @throw Error 日本語の辞書にないキーのとき
  [[nodiscard]] LocalizedText text(const TextKey& key) const;

  /// @brief キーが日本語の辞書にあることを確かめる
  /// @throw Error 日本語の辞書にないキーのとき
  void require(const TextKey& key) const;

  /// @brief 現在の言語
  [[nodiscard]] Language language() const noexcept { return m_language; }

 private:
  TextDictionary m_japanese;
  TextDictionary m_english;
  Language m_language;
};
