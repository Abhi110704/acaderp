#!/bin/bash
# group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
# usage: bash run_tests.sh [path/to/acaderp] [tests_dir]
HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd -- "$HERE/.." && pwd)"
BIN=${1:-"$ROOT/acaderp"}
DIR=${2:-"$HERE/tests"}
pass=0
total=0

for f in "$DIR"/T*.in; do
  [ -e "$f" ] || { echo "No test inputs found in: $DIR" >&2; exit 2; }
  b=${f%.in}
  total=$((total + 1))
  if diff -q <("$BIN" < "$f" 2>/dev/null) "$b.out" >/dev/null; then
    pass=$((pass + 1))
    echo "PASS $(basename "$b")"
  else
    echo "FAIL $(basename "$b")"
  fi
done

echo "$pass / $total passed"
[ "$pass" -eq "$total" ]
