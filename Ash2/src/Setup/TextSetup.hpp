#pragma once
#include <Siv3D.hpp>

#include "Config/TextCatalog.hpp"
#include "Config/TextTable.hpp"

/// 英訳ファイルのアセットパス
inline constexpr StringView kTranslationTomlPath = U"assets/translation.toml";
/// 文と訳にかかわる config のアセットパス
inline constexpr StringView kTextTomlPath = U"assets/config/text.toml";

/// @brief `assets/config/` の TOML を走査して、原本の文を集める
/// @throw Error 走査中の検証（`text_id` の欠落・重複など）に失敗したとき
[[nodiscard]] TextSources CollectConfigTexts();

/// @brief 辞書と言語設定を読み込んで `TextCatalog` を作る
///
/// 日本語の辞書は config を走査して作り、英語の辞書は `translation.toml`
/// から読む。訳の抜け・古さ・不要は起動時に検査せず、
/// `tools/check-translations.sh` で調べる。
/// @throw Error ファイルを開けない、または内容が不正なとき
[[nodiscard]] TextCatalog LoadTextCatalog();
