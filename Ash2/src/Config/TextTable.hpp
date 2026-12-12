#pragma once
#include <Siv3D.hpp>

#include "Config/TextCatalog.hpp"

/// @brief 走査で見つけた原本の文とその出どころ
struct SourcedText {
  /// 原本（日本語）の文
  String ja;
  /// 書かれているファイル（`config/title.toml` のような表記）
  String source;
};

/// `text_id` から原本の文と出どころへの表
using TextSources = HashTable<String, SourcedText>;

/// `translation.toml` の1文分
struct EnglishEntry {
  /// 訳したときの原本の文。原本が変わったかどうかの判定に使う
  String ja;
  /// 英訳
  String en;
};

/// `text_id` から英訳1文分への表
using EnglishTable = HashTable<String, EnglishEntry>;

/// 英訳がない原本の1文
struct MissingText {
  /// 原本の `text_id`
  String id;
  /// 原本（日本語）の文
  String ja;
};

/// @brief 訳の抜け・古さ・不要の一覧（いずれも `text_id` の昇順）
struct TranslationReport {
  /// 原本にあるのに英訳がない
  Array<MissingText> missing;
  /// 英訳の `ja` が今の原本と違う
  Array<String> stale;
  /// 原本にない英訳
  Array<String> unused;

  /// @brief 1件もないか
  [[nodiscard]] bool isClean() const {
    return missing.isEmpty() && stale.isEmpty() && unused.isEmpty();
  }
};

/// @brief TOML を全階層辿り、`ja` を持つテーブルを `out` に足す
/// @param source 出どころとして記録するファイルの表記
/// @throw Error `text_id` の欠落・型違い・使えない文字・重複、`ja` の型違い
void CollectTexts(const TOMLValue& toml, StringView source, TextSources& out);

/// @brief `translation.toml` を表にする
///
/// 各テーブルの `ja` と `en` だけを読み、他のフィールドは無視する。
/// @throw Error `ja` か `en` の欠落・型違い、`text_id` に使えない文字があるとき
[[nodiscard]] EnglishTable ParseTranslationToml(const TOMLValue& toml);

/// @brief 訳の検査結果を文章にする
///
/// 先頭に抜け・古さ・不要の件数を1行ずつ書き、続けて種類ごとに `text_id`
/// を1行ずつ並べる。抜けの行には `id  # 原文` の形で日本語の原文を添える。
/// 各行を LF で終える。
[[nodiscard]] String FormatTranslationReport(const TranslationReport& report);

/// @brief 原本と英訳を比べる
[[nodiscard]] TranslationReport CheckTranslations(
    const TextDictionary& japanese, const EnglishTable& english
);
