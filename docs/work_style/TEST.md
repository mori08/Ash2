# テスト

どこまでテストを書くか・評価の観点は [TEST_POLICY.md](../coding_style/TEST_POLICY.md) を参照。

## ツール

OpenSiv3D に同梱されている **Catch2** を使用する。
テストは Siv3D 環境内で動作するため、すべての Siv3D 型をそのままテスト可能。

## ファイル構成

```
Ash2/
├── src/        ← ゲームのソースコード
└── tests/      ← テストコード（*Test*.cpp）
```

1つのテスト対象につき1ファイルとし、`Test<対象名>.cpp` の名前をつける。
別の対象のテストを同じファイルに混ぜない。

## テストの実行

### テストのみ実行（bash からキャプチャ可能）

```bash
./tools/run-tests.sh
```

テスト完了後にゲームは起動しない。
Catch2 の出力はターミナルに直接表示される。

### 訳の抜け・古さ・不要を調べる

```bash
./tools/check-translations.sh
```

Debug 版を `ASH2_CHECK_TRANSLATIONS=1` で起動し、結果を `logs/translation.log` に書いて終了する。
抜けの一覧には日本語の原文が添えられる。

### ゲームを起動する（通常の開発フロー）

```bash
./tools/run.sh
```

テストは実行されない。ゲームのみ起動する。

## テスト実行時の環境

テストは `RegisterAssets()` とゲームループの手前で走り切る（`Ash2/src/Main.cpp`）。
テスト実行中はアセットが登録されておらず、フレームも回らず、入力も取得されていない。

## テストの書き方

`tests/` に `.cpp` ファイルを追加し、`_DEBUG` ガードで囲む。

テスト名は英語で書き、日本語はコメントで補足する（コンソール出力の文字化け対策）。

```cpp
#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>

#include "Component/WorldPos.hpp"

TEST_CASE("WorldPos::ToScreen - far objects have smaller y") {
  // 奥にあるものほどy座標が小さい
  WorldPos near{.w = 0.0, .h = 0.0, .d = 100.0};
  WorldPos far{.w = 0.0, .h = 0.0, .d = 500.0};
  REQUIRE(near.toScreen().y > far.toScreen().y);
}

#endif
```

（`tests/TestWorldPos.cpp` の冒頭より）

### 準備コードの共通化

準備は各テストファイル内の匿名 namespace にヘルパーとして置く。
2つ以上のファイルで同じヘルパーが必要になった時点で `tests/Support/` へ切り出す。
先回りして共通化しない。

Config のように全フィールドの初期化が要るものは、既定値を返すヘルパーを1つ用意し、
各テストは差分だけを上書きする。

## _DEBUG ガード

`#ifdef _DEBUG` で囲むことで、Release ビルドにはテストコードが含まれない。

## ログ出力

`ASH2_RUN_TESTS` 実行時は `APP_LOG` が無効化されるため、テストから呼ばれる
実装コードに `APP_LOG` があってもよい（`DebugOnly.cpp` が `AppDebug::testMode` を
立て、`Debug.hpp` の `APP_LOG` がそれを見て何もしなくなる）。

`Console <<` を直接書くとこの仕組みを通らず、Siv3D がコンソールウィンドウを開いて
Catch2 の出力が `run-tests.sh` 側に届かなくなる。ログは必ず `APP_LOG` 経由で出すこと。
