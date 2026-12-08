#!/usr/bin/env python3
import json
import subprocess
import sys

result = subprocess.run(
    ["git", "log", "main..HEAD", "--oneline"],
    capture_output=True,
    text=True,
    cwd=subprocess.run(
        ["git", "rev-parse", "--show-toplevel"],
        capture_output=True, text=True
    ).stdout.strip()
)

count = len([l for l in result.stdout.splitlines() if l.strip()])

if count > 1:
    print(json.dumps({
        "hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "additionalContext":
                f"確認: main..HEAD に {count} 件のコミットがあります。"
                "GIT.md の「コミットの整理」に沿っているか確認すること"
                "（論理的に異なる変更は別コミットのままでよい。"
                "typo・lint・ビルドエラーなど軽微な修正だけ直前の関連コミットにまとめる）。"
        }
    }))

sys.exit(0)
