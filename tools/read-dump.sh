#!/bin/bash
# logs/crash.dmp を cdb で開き、指定のフレームの変数を表示する
# 使い方:
#   ./tools/read-dump.sh <フレーム>           引数とローカル変数の一覧
#   ./tools/read-dump.sh <フレーム> <変数>    引数またはローカル変数の中身（メンバは . か -> でたどる）
# フレームは run-cdb.sh が出すスタックの番号（16進数）
#
# このスクリプトは確認なしで実行できるよう許可しているため、任意の cdb コマンドは受け付けない。
# cdb には外部のプログラムを動かす・ファイルに書く・通信する命令があり（.create・.load・.writemem・.server など）、
# ; で命令を続けて書けるため、引数は決まった形だけを通して cdb の命令に埋め込む
set -euo pipefail

REPO_ROOT=$(git rev-parse --show-toplevel)
DUMP="$REPO_ROOT/logs/crash.dmp"
PDB_DIR="$REPO_ROOT/Ash2/Intermediate/Ash2/Debug"
CDB=cdbX64.exe  # WinDbg の実行エイリアス（本体の cdb.exe はバージョン付きフォルダにある）

usage() {
  sed -n '3,5s/^# \?//p' "$0"
  exit 1
}

# 変数は「名前」に「.名前」「->名前」「[数字]」を続けたものだけを通す
IDENT='[A-Za-z_][A-Za-z0-9_]*'
VARIABLE_PATTERN="^$IDENT((\.|->)$IDENT|\[[0-9]+\])*\$"

if [[ $# -lt 1 || $# -gt 2 || ! $1 =~ ^[0-9a-f]+$ ]]; then
  usage
fi
FRAME="@\$curstack.Frames[0x$1]"
if [[ $# -eq 1 ]]; then
  COMMAND="dx -r1 $FRAME.Parameters; dx -r1 $FRAME.LocalVariables"
else
  if [[ ! $2 =~ $VARIABLE_PATTERN ]]; then
    echo "ERROR: 変数に使えない文字があります: $2"
    echo "使えるのは 名前・.名前・->名前・[数字] の組み合わせだけです"
    exit 1
  fi
  # .frame で移ると、引数とローカル変数のどちらも名前で引ける
  COMMAND=".frame 0x$1; dx -r3 $2"
fi

if [[ ! -f "$DUMP" ]]; then
  echo "ERROR: ダンプが見つかりません: $DUMP"
  exit 1
fi

# cdb の出力は CP932 のため UTF-8 に変換する
# コマンドの誤りで q まで届かなくても入力待ちで止まらないよう、標準入力を閉じる
# srv* を使うと PDB がシンボルキャッシュにコピーされ、ビルドごとに溜まるため、自前の PDB だけを使う
# 起動時の定型の出力を除くため、@@@ より後だけを表示する
# 引数の検査に漏れがあっても .shell で任意のプログラムを実行できないよう、-noshell でも封じる
"$CDB" -noshell -z "$DUMP" -y "$PDB_DIR" -c ".lines -e; .echo @@@; $COMMAND; q" < /dev/null 2>&1 \
  | iconv -f CP932 -t UTF-8 | tr -d '\r' \
  | sed -n '/^@@@$/,$p' | sed '1d; /^quit:$/d; /NatVis script/d'
