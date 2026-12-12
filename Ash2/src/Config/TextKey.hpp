#pragma once
#include <Siv3D.hpp>

/// @brief 表示文を指すキー（config の `text_id`）
struct TextKey {
  /// ゲーム全体で重ならない `text_id`
  String id;

  [[nodiscard]] bool operator==(const TextKey&) const = default;
};

/// @brief `text_id` に使える文字だけでできているか
/// @return `[A-Za-z0-9_-]+` に一致すれば true
[[nodiscard]] bool IsValidTextId(StringView id);

/// @brief `{ text_id, ja }` のテーブルから `TextKey` を読む
/// @param table `{ text_id, ja }` を持つ親のテーブル
/// @param key 親の中でのテーブルのキー名
/// @throw Error キーの欠落・型違い、`text_id` に使えない文字があるとき
[[nodiscard]] TextKey ReadTextKey(const TOMLValue& table, StringView key);
