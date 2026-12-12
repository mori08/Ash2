#!/bin/bash
# clang-tidy で静的解析を実行する
#
# - .cpp はそのファイルを対象にする
# - .hpp は同じ名前の .cpp（Ash2/src 配下）と Ash2/tests/Test<名前>.cpp のうち、あるものを対象にする
#   ヘッダは単体では解析できず、include している .cpp を通して検査されるため。
#   それ以外の include 元での取りこぼしは、PR で全 .cpp を検査する GitHub の clang-tidy ワークフローが拾う
#
# 使い方:
#   bash tools/run-tidy.sh src/foo.cpp src/bar.hpp
#   bash tools/run-tidy.sh $(git diff --name-only --diff-filter=d HEAD | grep -E '\.(cpp|hpp)$')
#
# オプション:
#   --jobs N   並列数（デフォルト: CPU コア数）

set -euo pipefail

# ---- 設定 ---------------------------------------------------------------

REPO=$(git rev-parse --show-toplevel)
PROJECT_WIN=$(cygpath -w "$REPO/Ash2")

: "${SIV3D_0_6_16:?環境変数 SIV3D_0_6_16 が設定されていません。Siv3D SDK のインストールを確認してください}"
SIV3D_WIN=$(cygpath -w "$SIV3D_0_6_16")

TIDY_WIN=$(cygpath -w "$REPO/Ash2/.tidy")
VCPKG_WIN=$(cygpath -w "$REPO/Ash2/vcpkg_installed/x64-windows/x64-windows/include")

: "${CLANG_TIDY:?環境変数 CLANG_TIDY が設定されていません。docs/SETUP.md「clang-format / clang-tidy」を参照してください}"
JOBS=$(nproc 2>/dev/null || echo "${NUMBER_OF_PROCESSORS:-4}")

# ---- 引数パース ---------------------------------------------------------

FILES=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --jobs) JOBS="$2"; shift ;;
        *)      FILES+=("$1") ;;
    esac
    shift
done

if [[ ${#FILES[@]} -eq 0 ]]; then
    echo "使い方: bash tools/run-tidy.sh [--jobs N] <ファイル...>" >&2
    exit 1
fi

# ---- 対象の決定 ---------------------------------------------------------

CPP_FILES=()
for f in "${FILES[@]}"; do
    case "$f" in
        *.cpp) CPP_FILES+=("$f") ;;
        *.hpp)
            name=$(basename "$f" .hpp)
            same=$(find "$REPO/Ash2/src" -name "$name.cpp" -print -quit)
            if [[ -n "$same" ]]; then CPP_FILES+=("$same"); fi
            test="$REPO/Ash2/tests/Test$name.cpp"
            if [[ -f "$test" ]]; then CPP_FILES+=("$test"); fi
            ;;
    esac
done

# 相対パス・絶対パス・ドライブ表記の違いによる重複を除く
if [[ ${#CPP_FILES[@]} -gt 0 ]]; then
    mapfile -t CPP_FILES < <(for f in "${CPP_FILES[@]}"; do cygpath -au "$f"; done | sort -u)
fi

if [[ ${#CPP_FILES[@]} -eq 0 ]]; then
    echo "clang-tidy: 検査する .cpp がないためスキップ"
    exit 0
fi

# ---- clang-tidy（並列実行 + 出力バッファ） ------------------------------

echo "=== clang-tidy (対象: ${#CPP_FILES[@]} ファイル, 並列数: $JOBS) ==="

TMPDIR_TIDY=$(mktemp -d)
trap 'rm -rf "$TMPDIR_TIDY"' EXIT

# 出力ファイル名は対象の並び順の番号にする（表示を入力順にそろえるため）
outfile_of() {
    printf '%s/%05d.out' "$TMPDIR_TIDY" "$1"
}

run_tidy_one() {
    local index="$1"
    local src="$2"
    local outfile
    outfile=$(outfile_of "$index")
    local target_win
    target_win=$(cygpath -w "$src")

    MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL="*" \
    "$CLANG_TIDY" \
        "--header-filter=.*Ash2[\\/](src|tests)[\\/].*" \
        "$target_win" \
        -- \
        --driver-mode=cl /std:c++latest /Zc:__cplusplus /utf-8 /EHsc \
        "/FI${PROJECT_WIN}\\src\\stdafx.h" \
        -D_DEBUG -D_WINDOWS \
        -D_ENABLE_EXTENDED_ALIGNED_STORAGE \
        -D_SILENCE_CXX20_CISO646_REMOVED_WARNING \
        -D_SILENCE_ALL_CXX23_DEPRECATION_WARNINGS \
        -D_SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS \
        "-I${TIDY_WIN}" "-I${PROJECT_WIN}\\src" "-I${PROJECT_WIN}" \
        -imsvc "${SIV3D_WIN}\\include" \
        -imsvc "${SIV3D_WIN}\\include\\ThirdParty" \
        -imsvc "$VCPKG_WIN" \
        > "$outfile" 2>&1
}

export -f outfile_of run_tidy_one
export TMPDIR_TIDY PROJECT_WIN SIV3D_WIN TIDY_WIN VCPKG_WIN CLANG_TIDY

# バッチで区切らず、空いた枠から順に流す
# xargs は1つでも失敗すると非ゼロで終わる
TIDY_FAILED=0
for i in "${!CPP_FILES[@]}"; do
    printf '%s\0%s\0' "$i" "${CPP_FILES[$i]}"
done | xargs -0 -n 2 -P "$JOBS" bash -c 'run_tidy_one "$1" "$2"' _ || TIDY_FAILED=1

for i in "${!CPP_FILES[@]}"; do
    echo "=== ${CPP_FILES[$i]} ==="
    cat "$(outfile_of "$i")"
    echo ""
done

if [[ $TIDY_FAILED -ne 0 ]]; then
    echo "clang-tidy: 警告またはエラーがあります" >&2
    exit 1
else
    echo "clang-tidy: 問題なし"
fi
