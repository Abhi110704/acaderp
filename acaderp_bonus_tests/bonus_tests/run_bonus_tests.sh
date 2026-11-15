#!/bin/bash
# group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
# usage: bash run_bonus_tests.sh <path-to-acaderp> [tests_dir]
# If tests_dir is omitted, the folder containing this script is used.
# Format-agnostic: only GPA / AVG / GRAD / ELIGIBLE lines are compared, so the wording of
# SAVED/LOADED/ERROR lines and the save-file format are up to the implementation.

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BIN=$(readlink -f "${1:-./acaderp}"); DIR=$(readlink -f "${2:-$HERE}")
[ -x "$BIN" ] || { echo "Binary not found: $BIN  (run make first, then pass its path)"; exit 2; }
pass=0; total=0
for exp in "$DIR"/B*.out; do
  [ -e "$exp" ] || { echo "No B*.out files in: $DIR"; exit 2; }
  n=$(basename "$exp" .out); total=$((total+1)); tmp=$(mktemp -d); ok=1; : > "$tmp/actual"
  printf 'this is not a save file\nCOMMAND 3 "STUDENT" "Z" "Bob"\n' > "$tmp/corrupt.sav"; : > "$tmp/empty.sav"
  for f in "$DIR"/$n.*.in; do
    (cd "$tmp" && timeout 60 "$BIN" < "$f" 2>/dev/null) | grep -E '^(GPA|AVG|GRAD|ELIGIBLE) ' >> "$tmp/actual"
    [ "${PIPESTATUS[0]}" -eq 0 ] || { ok=0; echo "  $n: $(basename "$f") exited non-zero / timed out"; }
  done
  if [ $ok -eq 1 ] && diff -q "$tmp/actual" "$exp" >/dev/null; then pass=$((pass+1)); echo "PASS $n"
  else echo "FAIL $n   (diff \"$tmp/actual\" \"$exp\")"; fi
done
echo "$pass / $total passed"
