#!/bin/sh
# Arg 1: qbc location (default: ./qbc)
#
# This is a compile-only sweep of the QBASIC testcases.

PREFIX="QBasic"

RESULTS_DIR="./tests/results/$PREFIX"
EXES_DIR="./tests/exes/$PREFIX"

mkdir -p "$RESULTS_DIR" "$EXES_DIR"

QBC_ARG=${1:-./qbc}
ROOT_DIR=$(pwd)

case "$QBC_ARG" in
    /*)
        QBC_CMD="$QBC_ARG"
        ;;
    ./*)
        QBC_CMD="$ROOT_DIR/${QBC_ARG#./}"
        ;;
    */*)
        QBC_CMD="$ROOT_DIR/$QBC_ARG"
        ;;
    *)
        QBC_CMD="$QBC_ARG"
        ;;
esac

OS=${CI_OS:-}
EXE_EXT=""
if [ "$OS" = "win" ]; then
    EXE_EXT=".exe"
fi

show_failure()
{
    cat "$RESULTS_DIR/$1-compile.txt"
}

LIST_FILE="$RESULTS_DIR/test_list.txt"
find ./tests/qbasic_testcases -name '*.bas' -print > "$LIST_FILE"

while IFS= read -r sourceFile
do
    [ -n "$sourceFile" ] || continue

    rel="$sourceFile"
    case "$rel" in
        ./tests/qbasic_testcases/*)
            rel=${rel#./tests/qbasic_testcases/}
            ;;
    esac

    rel_noext=${rel%.bas}
    safe=$(printf "%s" "$rel_noext" | tr '/ ' '__')

    TESTCASE=$rel_noext

    exePath="$EXES_DIR/$safe-output$EXE_EXT"
    compileOut="$RESULTS_DIR/$safe-compile.txt"

    rm -f "$exePath" 2>/dev/null

    "$QBC_CMD" -o "$ROOT_DIR/$exePath" "$ROOT_DIR/${sourceFile#./}" >"$ROOT_DIR/$compileOut" 2>&1
    ERR=$?

    (exit $ERR)
    assert_success_named "Compile" "Compilation Error:" show_failure "$safe"

done < "$LIST_FILE"
