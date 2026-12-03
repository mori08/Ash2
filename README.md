# 沼に焚べ

[![build-test](https://github.com/mori08/Ash2/actions/workflows/build-test.yml/badge.svg)](https://github.com/mori08/Ash2/actions/workflows/build-test.yml)
[![clang-format](https://github.com/mori08/Ash2/actions/workflows/clang-format.yml/badge.svg)](https://github.com/mori08/Ash2/actions/workflows/clang-format.yml)
[![clang-tidy](https://github.com/mori08/Ash2/actions/workflows/clang-tidy.yml/badge.svg)](https://github.com/mori08/Ash2/actions/workflows/clang-tidy.yml)
[![CodeQL](https://github.com/mori08/Ash2/actions/workflows/codeql.yml/badge.svg)](https://github.com/mori08/Ash2/actions/workflows/codeql.yml)

疑似3D視点のベルトアクションゲーム。奥行きを持つ2D表現でのアクションを目指した作品。

## 動作環境

- OS: Windows 10 / 11
- [Siv3D](https://siv3d.github.io/) v0.6.16

ビルドに必要なツールとセットアップ手順は [docs/SETUP.md](docs/SETUP.md) を参照。
設計と技術構成は [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) を参照。

## ライセンス

| 対象 | ライセンス |
|---|---|
| 下記以外のすべて（ソースコード・ドキュメント等） | [MIT License](LICENSE) |
| [`Ash2/App/assets/`](Ash2/App/assets/) 配下 | 著作権を留保（[LICENSE](Ash2/App/assets/LICENSE)） |
| [`Ash2/App/engine/`](Ash2/App/engine/) 配下（下記 2 行を除く）・`Ash2/App/icon.ico` | [Siv3D](https://siv3d.github.io/) v0.6.16 同梱物、MIT License（[LICENSE](Ash2/App/engine/LICENSE)） |
| [`Ash2/App/engine/font/`](Ash2/App/engine/font/) 配下 | Siv3D 同梱のフォント。各フォルダ内の LICENSE に従う（SIL OFL 1.1 など） |
| [`Ash2/App/engine/soundfont/`](Ash2/App/engine/soundfont/) | Siv3D 同梱のサウンドフォント。パブリックドメイン（[GMGSx.sf2.txt](Ash2/App/engine/soundfont/GMGSx.sf2.txt)） |

<!--
  未対応:
  - assets/sounds/ 追加時に「AI を利用していない箇所」へ音声素材の行を足す
-->

## AI の利用について

### AI を利用している箇所

- ソースコードの記述
- ドキュメントの記述
- 設定ファイルの記述
- シナリオテキストの校正・推敲、および多言語への翻訳

いずれも、方針の決定・設計判断・出力のレビューは作者が行っています。

### AI を利用していない箇所

- 画像素材（[`Ash2/App/assets/images/`](Ash2/App/assets/images/)）— EDGE を使用
- シナリオ原文
