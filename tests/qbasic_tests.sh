#!/bin/bash
# Arg 1: qb54 location

PREFIX="qbasic"

ROOT_DIR=$(cd "$(dirname "$0")/.." && pwd)

RESULTS_DIR="$ROOT_DIR/tests/results/$PREFIX"

mkdir -p "$RESULTS_DIR"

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

# The wrapper script (assert.sh) normally sources this file and provides these
# helpers.  Make the script directly executable too by defining fallbacks here
# if they are not already available.
if ! command -v assert_success_named >/dev/null 2>&1; then
    if [ -z "${GREEN:-}" ] || [ -z "${RED:-}" ]; then
        . "$ROOT_DIR/tests/colors.sh"
    fi

    TEST_COUNT=${TEST_COUNT:-0}
    TOTAL_RESULT=${TOTAL_RESULT:-0}

    assert_success_named ()
    {
        local result=$?
        local name=$1
        local errormsg=$2
        shift 2

        TEST_COUNT=$((TEST_COUNT + 1))
        printf "$PREFIX: $TEST_COUNT:"
        if ! [ -z "$TESTCASE" ]; then printf " $TESTCASE:"; fi
        if ! [ -z "$name" ]; then printf " $name:"; fi

        if [ "$result" -eq 0 ]; then
            echo "$GREEN PASS!$RESET"
        else
            printf "$RED FAILURE!$RESET"
            if ! [ -z "$errormsg" ]; then
                echo " - $errormsg"
            else
                echo
            fi
            TOTAL_RESULT=$((TOTAL_RESULT + 1))
            if [ $# -gt 0 ]; then
                "$@"
            fi
        fi
    }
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

    "$QB64_PATH" -x -z1 "$sourceFile" -o "$RESULTS_DIR/$test - output$EXE_SUFFIX" >"$RESULTS_DIR/$test-compile_result.txt" 2>&1
    ERR=$?

    (exit $ERR)
    assert_success_named "Compile" "Compilation Error:" show_failure "$test"
done

# Return the accumulated result when this script is executed directly.
if [ "${0##*/}" = "qbasic_tests.sh" ]; then
    exit $TOTAL_RESULT
fi
