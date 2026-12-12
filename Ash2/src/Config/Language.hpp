#pragma once
#include <Siv3D.hpp>

/// @brief 表示言語
enum class Language : uint8 {
  Japanese,
  English,
};

/// @brief `text.toml` の `default_language` の値から言語を得る
/// @param code `"ja"` または `"en"`
/// @throw Error それ以外の値のとき
[[nodiscard]] Language ParseLanguage(StringView code);
