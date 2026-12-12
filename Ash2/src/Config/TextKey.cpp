#include "Config/TextKey.hpp"

#include "Config/TomlTable.hpp"

bool IsValidTextId(StringView id) {
  if (id.isEmpty()) return false;
  return std::ranges::all_of(id, [](char32 c) {
    return (U'a' <= c && c <= U'z') || (U'A' <= c && c <= U'Z') ||
           (U'0' <= c && c <= U'9') || c == U'_' || c == U'-';
  });
}

TextKey ReadTextKey(const TOMLValue& table, StringView key) {
  const TomlTable t{TomlMember(table, key)};
  TextKey textKey{.id = t.get<String>(U"text_id")};
  // ja は原本の文。ここでは使わないが、走査が拾えるよう欠落を許さない
  (void)t.get<String>(U"ja");
  if (!IsValidTextId(textKey.id)) {
    throw Error{U"text_id に使えない文字がある"};
  }
  return textKey;
}
