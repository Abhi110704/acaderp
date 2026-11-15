#!/bin/bash
# group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
# usage: ./run_tests.sh [path/to/acaderp] [tests_dir]
BIN=${1:-./acaderp}; DIR=${2:-tests}; pass=0; total=0
for f in "$DIR"/T*.in; do
  b=${f%.in}; total=$((total+1))
  if diff -q <("$BIN" < "$f" 2>/dev/null) "$b.out" >/dev/null; then pass=$((pass+1)); echo "PASS $(basename $b)"
  else echo "FAIL $(basename $b)   (diff <($BIN < $f 2>/dev/null) $b.out)"; fi
done
echo "$pass / $total passed"; [ $pass -eq $total ]
