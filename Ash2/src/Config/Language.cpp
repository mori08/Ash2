#include "Config/Language.hpp"

Language ParseLanguage(StringView code) {
  if (code == U"ja") return Language::Japanese;
  if (code == U"en") return Language::English;
  throw Error{U"language が ja でも en でもない"};
}
