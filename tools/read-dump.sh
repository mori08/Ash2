#!/bin/bash
# logs/crash.dmp を cdb で開き、指定のフレームの変数を表示する
# 使い方:
#   ./tools/read-dump.sh <フレーム>           引数とローカル変数の一覧
#   ./tools/read-dump.sh <フレーム> <変数>    引数またはローカル変数の中身（メンバは . でたどる）
#   ./tools/read-dump.sh -c '<cdb コマンド>'  指定のコマンドの結果
# フレームは run-cdb.sh が出すスタックの番号（16進数）
set -euo pipefail

REPO_ROOT=$(git rev-parse --show-toplevel)
DUMP="$REPO_ROOT/logs/crash.dmp"
PDB_DIR="$REPO_ROOT/Ash2/Intermediate/Ash2/Debug"
CDB=cdbX64.exe  # WinDbg の実行エイリアス（本体の cdb.exe はバージョン付きフォルダにある）

usage() {
  sed -n '3,6s/^# \?//p' "$0"
  exit 1
}

if [[ ${1-} == -c && $# -eq 2 ]]; then
  COMMAND=$2
elif [[ $# -ge 1 && $# -le 2 && $1 =~ ^[0-9a-f]+$ ]]; then
  FRAME="@\$curstack.Frames[0x$1]"
  if [[ $# -eq 1 ]]; then
    COMMAND="dx -r1 $FRAME.Parameters; dx -r1 $FRAME.LocalVariables"
  else
    # .frame で移ると、引数とローカル変数のどちらも名前で引ける
    COMMAND=".frame 0x$1; dx -r3 $2"
  fi
else
  usage
fi

if [[ ! -f "$DUMP" ]]; then
  echo "ERROR: ダンプが見つかりません: $DUMP"
  exit 1
fi

# cdb の出力は CP932 のため UTF-8 に変換する
# コマンドの誤りで q まで届かなくても入力待ちで止まらないよう、標準入力を閉じる
# srv* を使うと PDB がシンボルキャッシュにコピーされ、ビルドごとに溜まるため、自前の PDB だけを使う
# 起動時の定型の出力を除くため、@@@ より後だけを表示する
"$CDB" -z "$DUMP" -y "$PDB_DIR" -c ".lines -e; .echo @@@; $COMMAND; q" < /dev/null 2>&1 \
  | iconv -f CP932 -t UTF-8 | tr -d '\r' \
  | sed -n '/^@@@$/,$p' | sed '1d; /^quit:$/d; /NatVis script/d'
