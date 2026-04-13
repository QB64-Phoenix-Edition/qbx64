#!/bin/bash
# Arg 1: qb54 location

PREFIX="QBasic"

ROOT_DIR=$(cd "$(dirname "$0")/.." && pwd)

RESULTS_DIR="$ROOT_DIR/tests/results/$PREFIX"
EXES_DIR="$ROOT_DIR/tests/exes/$PREFIX"

mkdir -p "$RESULTS_DIR"
mkdir -p "$EXES_DIR"

QB64=$1

case "$QB64" in
    /*) QB64_PATH="$QB64" ;;
    *) QB64_PATH="$ROOT_DIR/$QB64" ;;
esac

EXE_SUFFIX=""
if [ "$CI_OS" = "win" ]; then
    EXE_SUFFIX=".exe"
fi

if ! command -v cp_if_exists >/dev/null 2>&1; then
    cp_if_exists ()
    (
        [ -f "$1" ] && cp "$1" "$2"
    )
fi

show_failure()
{
    cat "$RESULTS_DIR/$1-compile_result.txt"

    if [ -f "$RESULTS_DIR/$1-compilelog.txt" ]; then
        cat "$RESULTS_DIR/$1-compilelog.txt"
    else
        echo "(no compilelog produced by compiler)"
    fi
}

for sourceFile in $(find "$ROOT_DIR/tests/qbasic_testcases/n54/" -name '*.bas') \
                  "$ROOT_DIR"/tests/qbasic_testcases/open_gl/*.bas \
                  $(find "$ROOT_DIR/tests/qbasic_testcases/pete" -name '*.bas') \
                  $(find "$ROOT_DIR/tests/qbasic_testcases/qb45com" -name '*.bas') \
                  $(find "$ROOT_DIR/tests/qbasic_testcases/thebob" -name '*.bas') \
                  "$ROOT_DIR"/tests/qbasic_testcases/misc/*.bas
do 
    test=$(basename "$sourceFile" .bas)

    TESTCASE=$test

    # Clear out repo temp folder before next compile, avoids stale debug artifacts.
    rm -fr "$ROOT_DIR/internal/temp"/*

    "$QB64_PATH" -x -z1 "$sourceFile" -o "$EXES_DIR/$test-output$EXE_SUFFIX" >"$RESULTS_DIR/$test-compile_result.txt" 2>&1
    ERR=$?
    cp_if_exists "$ROOT_DIR/internal/temp/compilelog.txt" "$RESULTS_DIR/$test-compilelog.txt"

    (exit $ERR)
    assert_success_named "Compile" "Compilation Error:" show_failure "$test"
done
