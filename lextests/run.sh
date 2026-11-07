#!/bin/sh
# Lexer tests: ok/*.ifj must finish with exit code 0, err/*.ifj with exit code 1.
# Usage: ./run.sh [path to scanner_test binary]
BIN=${1:-./scanner_test}
DIR=$(dirname "$0")
pass=0; fail=0
for f in "$DIR"/ok/*.ifj; do
  "$BIN" < "$f" > /dev/null 2>&1; rc=$?
  if [ $rc -eq 0 ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "FAIL (expected 0, got $rc): $f"; fi
done
for f in "$DIR"/err/*.ifj; do
  "$BIN" < "$f" > /dev/null 2>&1; rc=$?
  if [ $rc -eq 1 ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "FAIL (expected 1, got $rc): $f"; fi
done
echo "passed: $pass, failed: $fail"
