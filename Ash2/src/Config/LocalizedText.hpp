#pragma once
#include <Siv3D.hpp>

class TextCatalog;

/// @brief 現在の言語に解決済みの表示文
///
/// `TextCatalog` だけが作れる。画面に出す文を `String` のまま直書きすると
/// `TextDrawable` に渡せずコンパイルエラーになる。
class LocalizedText {
 public:
  /// @brief 描画する文字列
  [[nodiscard]] const String& str() const noexcept { return m_text; }

 private:
  friend class TextCatalog;

  explicit LocalizedText(String text) : m_text{std::move(text)} {}

  String m_text;
};
