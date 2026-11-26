#!/usr/bin/env bash
# IFJ 2026/27
#
# End-to-end tests of the compiler: compiles each IFJ26 program, checks the
# exit code of the compiler and, if an expected output exists, runs the
# generated IFJcode26 in the interpreter and compares its output.
#
# [AI] Claude (Anthropic): whole script, prompt: "Napis skript, ktory spusti
# vsetky testy cez prekladac a interpret a porovna navratove kody a vystup."
#
# Test = files with the same name in one directory:
#   X.scala or X.ifj   IFJ26 program (required)
#   X.in               standard input of the program (optional)
#   X.out              expected standard output (optional; without it the
#                      interpreter is not run, only the compiler exit code
#                      is checked)
#   X.rc               expected exit code of the compiler (default 0)
#   X.irc              expected exit code of the interpreter (default 0)
#
# Usage:
#   tests/run_tests.sh [-v] [-k] [DIR_OR_FILE ...]
#     -v   show diff of the output and stderr of failed tests
#     -k   keep generated .ifjcode files in tests/out/
#   Without arguments: tests/examples/basic and tests/cases (if they exist).
#
# Interpreter is searched in: $IC26INT, tools/ic26int-windows-x86_64.exe,
# tools/ic26int-linux-x86_64, ic26int in PATH, Merlin path.

set -u

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT" || exit 1

verbose=0
keep=0
args=()
for a in "$@"; do
    case $a in
        -v) verbose=1 ;;
        -k) keep=1 ;;
        -h|--help) sed -n '2,27p' "$0"; exit 0 ;;
        *) args+=("$a") ;;
    esac
done

# --- build ---------------------------------------------------------------
MAKE=$(command -v make || command -v mingw32-make || true)
if [[ -z $MAKE ]]; then
    echo "ERROR: make not found" >&2; exit 2
fi
if ! "$MAKE" -s > /tmp/ifj_build.log 2>&1; then
    echo "ERROR: build failed:" >&2; cat /tmp/ifj_build.log >&2; exit 2
fi
if grep -q -i "warning" /tmp/ifj_build.log; then
    echo "WARNING: build produced warnings:"; cat /tmp/ifj_build.log
fi

COMPILER=
for c in ./my_program ./my_program.exe; do
    [[ -x $c ]] && COMPILER=$c && break
done
if [[ -z $COMPILER ]]; then
    echo "ERROR: compiler binary not found after make" >&2; exit 2
fi

# --- interpreter ---------------------------------------------------------
INTERP=${IC26INT:-}
if [[ -z $INTERP ]]; then
    for c in tools/ic26int-windows-x86_64.exe tools/ic26int-linux-x86_64 \
             "$(command -v ic26int 2>/dev/null)" /pub/courses/ifj/ic26int/linux/ic26int; do
        [[ -n $c && -f $c ]] && INTERP=$c && break
    done
fi
[[ -n $INTERP && ! -x $INTERP ]] && chmod +x "$INTERP" 2>/dev/null

# Windows programs may print CRLF, compare outputs without CR there
strip_cr=0
[[ $INTERP == *.exe ]] && strip_cr=1

# --- collect tests -------------------------------------------------------
if ((${#args[@]} == 0)); then
    for d in tests/examples/basic tests/cases; do
        [[ -d $d ]] && args+=("$d")
    done
fi

tests=()
for a in "${args[@]}"; do
    if [[ -d $a ]]; then
        while IFS= read -r f; do tests+=("$f"); done < <(find "$a" -type f \( -name '*.scala' -o -name '*.ifj' \) | sort)
    elif [[ -f $a ]]; then
        tests+=("$a")
    else
        echo "WARNING: $a does not exist"
    fi
done
if ((${#tests[@]} == 0)); then
    echo "No tests found."; exit 2
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
((keep)) && mkdir -p tests/out

# Reads expected exit code from file, default value if it does not exist
expected_code() {
    if [[ -f $1 ]]; then tr -d ' \r\n' < "$1"; else echo "$2"; fi
}

passed=0
failed=0
skipped=0

for src in "${tests[@]}"; do
    base=${src%.*}
    name=${base#"$ROOT/"}
    exp_rc=$(expected_code "$base.rc" 0)
    exp_irc=$(expected_code "$base.irc" 0)
    input=/dev/null
    [[ -f $base.in ]] && input=$base.in

    # 1) compiler
    "$COMPILER" < "$src" > "$tmp/code.ifjcode" 2> "$tmp/compiler.err"
    rc=$?
    ((keep)) && cp "$tmp/code.ifjcode" "tests/out/$(basename "$base").ifjcode"

    if [[ $rc != "$exp_rc" ]]; then
        echo "FAIL  $name: compiler exit code $rc, expected $exp_rc"
        ((verbose)) && sed 's/^/        /' "$tmp/compiler.err"
        failed=$((failed + 1))
        continue
    fi

    # Only the compiler exit code is checked (error tests or no .out file)
    if [[ $exp_rc != 0 || ! -f $base.out ]]; then
        echo "OK    $name (compiler: $rc)"
        passed=$((passed + 1))
        continue
    fi

    # 2) interpreter
    if [[ -z $INTERP ]]; then
        echo "SKIP  $name: interpreter not found (set IC26INT)"
        skipped=$((skipped + 1))
        continue
    fi
    "$INTERP" "$tmp/code.ifjcode" < "$input" > "$tmp/actual.out" 2> "$tmp/interp.err"
    irc=$?
    if [[ $irc != "$exp_irc" ]]; then
        echo "FAIL  $name: interpreter exit code $irc, expected $exp_irc"
        ((verbose)) && sed 's/^/        /' "$tmp/interp.err" | head -20
        failed=$((failed + 1))
        continue
    fi

    # 3) output
    if ((strip_cr)); then
        tr -d '\r' < "$tmp/actual.out" > "$tmp/a"; tr -d '\r' < "$base.out" > "$tmp/e"
    else
        cp "$tmp/actual.out" "$tmp/a"; cp "$base.out" "$tmp/e"
    fi
    if diff -q "$tmp/e" "$tmp/a" > /dev/null; then
        echo "OK    $name"
        passed=$((passed + 1))
    else
        echo "FAIL  $name: output differs"
        ((verbose)) && diff "$tmp/e" "$tmp/a" | head -30 | sed 's/^/        /'
        failed=$((failed + 1))
    fi
done

echo
echo "passed: $passed, failed: $failed, skipped: $skipped (compiler: $COMPILER, interpreter: ${INTERP:-none})"
((failed == 0))
