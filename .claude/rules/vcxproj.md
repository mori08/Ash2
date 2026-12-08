---
paths:
  - "Ash2/*.vcxproj"
---

# .vcxproj の編集

`Ash2.vcxproj` は全体を読まず、Grep で対象箇所だけ探す。

## ファイルを追加するとき

同じ種類の項目の並びに1行追記する。`.vcxproj.filters` は作らない。

| 種類 | 検索語 | 記入例 |
|------|--------|--------|
| ヘッダー | `ClInclude` | `<ClInclude Include="src\<Dir>\NewFile.hpp" />` |
| ソース | `ClCompile Include="src` | `<ClCompile Include="src\<Dir>\NewFile.cpp" />` |
| テスト | `ClCompile Include="tests` | `<ClCompile Include="tests\Test<対象名>.cpp" />` |

## コンパイラフラグを変更するとき

`AdditionalOptions` で検索する。Debug / Release の2箇所にある。
