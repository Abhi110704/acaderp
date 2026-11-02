#!/usr/bin/env bash
# group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
compiler="${CXX:-g++}"
flags=(-std=c++17 -Wall -Wextra -pedantic -Werror)
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
binary="$tmpdir/acaderp"
"$compiler" "${flags[@]}" "$root/src/grp_20_AcadERP.cpp" -o "$binary"
"$compiler" "${flags[@]}" "$root/tests/grp_20_CourseMaterialCopy.cpp" -o "$tmpdir/course_material_copy"
"$tmpdir/course_material_copy"

error_message() {
  case "$1" in
    E_PARSE) printf 'Invalid command syntax' ;;
    E_DUPLICATE) printf 'Entity already exists' ;;
    E_UNKNOWN_STUDENT) printf 'Student not found' ;;
    E_UNKNOWN_COURSE) printf 'Course not found' ;;
    E_COURSE_DEF) printf 'Invalid course definition' ;;
    E_GRADE_SYMBOL) printf 'Invalid grade symbol' ;;
    E_GRADE_TYPE) printf 'Grade does not match course type' ;;
    E_NOT_REGISTERED) printf 'No matching registration' ;;
    E_GRADE_FINAL) printf 'Grade is already final' ;;
    E_THESIS_TRANSITION) printf 'Invalid thesis transition' ;;
    E_THESIS_TERMINATED) printf 'Thesis is terminated' ;;
    E_ALREADY_PASSED) printf 'Course already passed' ;;
    E_DUP_REG) printf 'Registration is already open' ;;
    E_PREREQ) printf 'Prerequisite not met' ;;
    E_ANTIREQ) printf 'Anti-requisite already passed' ;;
    E_CREDIT_LIMIT) printf 'Term credit limit exceeded' ;;
    E_THESIS_NOT_ALLOWED) printf 'Thesis eligibility requirements not met' ;;
    E_NO_GPA) printf 'No GPA eligible attempts' ;;
    E_SAVE_IO) printf 'Could not write save file' ;;
    E_LOAD_IO) printf 'Could not read save file' ;;
    E_LOAD_FORMAT) printf 'Save file is invalid or incompatible' ;;
    E_OPERATOR) printf 'Grade changes require the DEAN token' ;;
    E_CORRECTION) printf 'Grade correction is not valid' ;;
    E_NOT_FINAL) printf 'Only a final grade can be corrected' ;;
    *) echo "No stderr expectation is defined for $1" >&2; return 1 ;;
  esac
}

expected_stderr() {
  local expected_file="$1" stderr_file="$2" code
  : > "$stderr_file"
  while IFS= read -r code; do
    error_message "$code" >> "$stderr_file"
    printf '\n' >> "$stderr_file"
  done < <(awk '$1 == "ERROR" { print $3 }' "$expected_file")
}

passed=0
for input in "$root"/tests/MT26009_MT26017_T*.in; do
  [[ -e "$input" ]] || { echo "No test inputs found" >&2; exit 1; }
  name="${input%.in}"
  actual="$tmpdir/actual.out"
  actual_err="$tmpdir/actual.err"
  expected="$tmpdir/expected.out"
  expected_err="$tmpdir/expected.err"
  normalized="$tmpdir/actual.normalized.out"
  if ! "$binary" < "$input" > "$actual" 2> "$actual_err"; then
    echo "FAIL $(basename "$input"): program exited non-zero" >&2
    exit 1
  fi
  awk '{ sub(/\r$/, ""); print }' "${name}.out" > "$expected"
  expected_stderr "$expected" "$expected_err"
  awk '{ sub(/\r$/, ""); print }' "$actual" > "$normalized"
  if diff -u "$expected" "$normalized" && diff -u "$expected_err" "$actual_err"; then
    ((passed+=1))
  else
    echo "FAIL $(basename "$input")" >&2
    exit 1
  fi
done
if ((passed != 36)); then
  echo "Expected 36 command fixtures, found $passed" >&2
  exit 1
fi

printf 'ACADERP_SAVE 1\nCOMMAND 3 "STUDENT" "Z" "Bob"\nCOMMAND 3 "STUDENT" "Z" "Bob"\n' > "$tmpdir/MT26009_bad.save"
bonus_input="$root/tests/MT26009_MT26017_BonusRoundTrip.in"
bonus_actual="$tmpdir/bonus.actual.out"
bonus_expected="$tmpdir/bonus.expected.out"
bonus_normalized="$tmpdir/bonus.normalized.out"
bonus_actual_err="$tmpdir/bonus.actual.err"
bonus_expected_err="$tmpdir/bonus.expected.err"
if ! (cd "$tmpdir" && "$binary" < "$bonus_input" > "$bonus_actual" 2> "$bonus_actual_err"); then
  echo "FAIL MT26009_MT26017_BonusRoundTrip.in: program exited non-zero" >&2
  exit 1
fi
awk '{ sub(/\r$/, ""); print }' "$root/tests/MT26009_MT26017_BonusRoundTrip.out" > "$bonus_expected"
expected_stderr "$bonus_expected" "$bonus_expected_err"
awk '{ sub(/\r$/, ""); print }' "$bonus_actual" > "$bonus_normalized"
diff -u "$bonus_expected" "$bonus_normalized"
diff -u "$bonus_expected_err" "$bonus_actual_err"

echo "Passed $passed command fixtures, the SAVE/LOAD/DEAN-change integration case, and the CourseMaterial deep-copy test"

