#!/bin/bash
# Usage (from the release folder):  bash tests/run_tests.sh [path-to-luin]
# Runs every tests/*.sx and tests/whats_new/*.sx and compares the output with tests/expected/.
# A file <name>.in next to a test is used as its standard input (for ask).
LUIN="${1:-bin/linux/luin}"
pass=0; fail=0
for f in tests/*.sx tests/whats_new/*.sx; do
  rel="${f#tests/}"; n="${rel%.sx}"; n="${n//\//_}"
  in="${f%.sx}.in"; [ -f "$in" ] || in=/dev/null
  if diff -q <("$LUIN" --no-update-check "$f" < "$in" 2>&1) "tests/expected/$n.out" >/dev/null; then
    echo "PASS  $n"; pass=$((pass+1))
  else
    echo "FAIL  $n"; fail=$((fail+1))
  fi
done
echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
