#!/bin/bash
# ゲームを cdb の下で起動し、クラッシュしたらその瞬間のフルダンプを残す
set -euo pipefail

REPO_ROOT=$(git rev-parse --show-toplevel)

# --section <name> で開始セクションを指定する（ASH2_START_SECTION を設定して起動する）
if [[ $# -gt 0 ]]; then
  if [[ "$1" != "--section" || $# -ne 2 ]]; then
    echo "使い方: $0 [--section <name>]"
    exit 1
  fi
  export ASH2_START_SECTION="$2"
fi

EXE="$REPO_ROOT/Ash2/App/Ash2(debug).exe"
PDB_DIR="$REPO_ROOT/Ash2/Intermediate/Ash2/Debug"
CDB=cdbX64.exe  # WinDbg の実行エイリアス（本体の cdb.exe はバージョン付きフォルダにある）

LOG_DIR="$REPO_ROOT/logs"
DUMP="$LOG_DIR/crash.dmp"
CDB_LOG="$LOG_DIR/cdb.log"
SCREENSHOT_DIR="$REPO_ROOT/Ash2/App/screenshots"
MAX_FRAMES=50

if [[ ! -f "$EXE" ]]; then
  echo "ERROR: 実行ファイルが見つかりません: $EXE"
  echo "先にビルドを実行してください: ./tools/build.sh"
  exit 1
fi

# このスクリプトはビルドを行わないため、古い exe を黙って実行してしまわないよう
# ソースとのタイムスタンプを比較する
STALE=$(find "$REPO_ROOT/Ash2/src" "$REPO_ROOT/Ash2/tests" "$REPO_ROOT/Ash2/Ash2.vcxproj" \
  -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.vcxproj' \) \
  -newer "$EXE" -print -quit)
if [[ -n "$STALE" ]]; then
  echo "ERROR: 実行ファイルがソースより古いです: $STALE"
  echo "先にビルドを実行してください: ./tools/build.sh"
  exit 1
fi

mkdir -p "$LOG_DIR"
rm -f "$DUMP"
rm -f "$SCREENSHOT_DIR"/*.png

# 止まったときの処理（全イベント共通）
ON_CRASH=".lastevent; .echo @@@; kn $MAX_FRAMES; .echo @@@; .dump /ma /o $DUMP; q"

CONFIG=$(mktemp)
trap 'rm -f "$CONFIG"' EXIT

cat > "$CONFIG" <<EOF
.lines -e
sxi out
sxi ld
sxe -c "$ON_CRASH" av
sxe -c "$ON_CRASH" dz
sxe -c "$ON_CRASH" bpe
sxe -c "$ON_CRASH" eh
sxe -c "$ON_CRASH" -c2 "$ON_CRASH" sbo
sxe -c "$ON_CRASH" sov
sxe -c "$ON_CRASH" ii
sxe -c "$ON_CRASH" *
g
q
EOF

echo "Launching under cdb: $EXE"
# cdb の出力は CP932 のため UTF-8 に変換する
# mktemp は /tmp/... 形式を返すため、cdb には Windows のパスに直して渡す
# 自前の PDB は srv* より先に探させる（srv* で見つかるとシンボルキャッシュにコピーされ、ビルドごとに溜まる）
# cdb の出力は定型の行が大半のため、ログに残して要点だけを表示する
if ! "$CDB" -G -y "$PDB_DIR;srv*" -cf "$(cygpath -m "$CONFIG")" "$EXE" 2>&1 \
  | iconv -f CP932 -t UTF-8 | grep -v 'NatVis script' > "$CDB_LOG"; then
  echo "ERROR: cdb が異常終了しました。ログ: $CDB_LOG"
  exit 1
fi

if [[ -f "$DUMP" ]]; then
  grep '^Last event' "$CDB_LOG"
  # kn の出力から番地・オフセット・モジュール名を除き、Main までを表示する
  sed -n '/^@@@$/,/^@@@$/p' "$CDB_LOG" | sed -E \
    -e '/^(@@@| #|\*\*\*)/d' \
    -e 's/^([0-9a-f]+) ([0-9a-f`]+|\(Inline Function\)) [-0-9a-f`]+ +/\1 /' \
    -e 's/Ash2_debug_!//; s/\+0x[0-9a-f]+//' \
    -e 's#\\#/#g; s# @ ([0-9]+)\]$#:\1]#' -e "s#$REPO_ROOT/##" \
    -e '/^[0-9a-f]+ Main /q'
  echo "ERROR: クラッシュしました。ダンプ: $DUMP"
  exit 1
fi
echo "正常に終了しました"
