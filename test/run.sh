#!/bin/sh
# lmake のゴールデンファイルテスト。
#
# test/cases/ 配下の各ディレクトリを作業ディレクトリにコピーし、
# そこで lmake を実行して生成される Makefile がゴールデンファイル
# (test/golden/<ケース名>.golden) と一致するか確認する。
#
# 使い方:
#   test/run.sh            # テスト実行
#   test/run.sh --update   # ゴールデンファイルを再生成
#
# 環境変数:
#   LMAKE  テスト対象の lmake (デフォルト: <pack>/lmake)
set -u

TESTDIR=$(cd "$(dirname "$0")" && pwd)
PACK=$(dirname "$TESTDIR")
LMAKE=${LMAKE:-$PACK/lmake}
CASES_DIR=$TESTDIR/cases
GOLDEN_DIR=$TESTDIR/golden

update=0
if [ "${1:-}" = "--update" ]; then
  update=1
  mkdir -p "$GOLDEN_DIR"
fi

work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT INT TERM

fail=0

# $1 = ケース名 (ゴールデンファイル名になる)
# $2 = ケースディレクトリ
run_case() {
  name=$1
  src=$2
  case=$work/case-$name
  tmp=$work/tmp-$name
  mkdir -p "$case" "$tmp"
  cp -R "$src/." "$case/"

  # lmake は temporary-directory (TMPDIR) に lmake.<time>.<pid> という名前で
  # Makefile を書き出す。TMPDIR を空ディレクトリに差し替えて捕捉する。
  # lmake-task-list なら make は実行されない。
  (cd "$case" && TMPDIR=$tmp "$LMAKE" lmake-task-list >/dev/null 2>&1)

  set -- "$tmp"/lmake.*
  if [ ! -f "$1" ]; then
    echo "FAIL $name: Makefile が生成されなかった"
    fail=1
    return
  fi
  if [ $# -ne 1 ]; then
    echo "FAIL $name: Makefile が複数生成された"
    fail=1
    return
  fi
  generated=$1
  golden=$GOLDEN_DIR/$name.golden

  if [ $update -eq 1 ]; then
    cp "$generated" "$golden"
    echo "UPDATE $name"
  elif [ ! -f "$golden" ]; then
    echo "FAIL $name: ゴールデンファイルがない ($golden)"
    fail=1
  elif diff -u "$golden" "$generated"; then
    echo "PASS $name"
  else
    echo "FAIL $name: ゴールデンファイルと不一致"
    fail=1
  fi
}

for d in "$CASES_DIR"/*/; do
  [ -d "$d" ] || continue
  run_case "$(basename "$d")" "$d"
done

exit $fail
