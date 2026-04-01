#!/bin/sh
# Arg 1: qbc location (default: ./qbc)
# Arg 2: Optional category to test (directory name under tests/compile_tests)
# Arg 3: Optional glob for tests to run (default: *.bas)
#
# Alternate form:
#   compile_tests.sh <qbc> --file <path/to/test.bas>

PREFIX="Compilation"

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

if [ "${2:-}" = "--file" ]; then
    SINGLE_FILE=${3:-}
    if [ -z "$SINGLE_FILE" ]; then
        echo "Missing --file argument" >&2
        exit 2
    fi
    CATEGORY=""
    TESTS_TO_RUN=""
else
    CATEGORY=${2:-}
    TESTS_TO_RUN=${3:-"*.bas"}
    SINGLE_FILE=""
fi

show_failure()
{
    cat "$RESULTS_DIR/$1-$2-compile.txt"
}

show_diff()
{
    cat "$RESULTS_DIR/$1-$2-diff.txt"
}

# This env variable exists when running in CI. It can also be defined locally.
# This is either win, lnx, or osx.
OS=${CI_OS:-}
EXE_EXT=""
if [ "$OS" = "win" ]; then
    EXE_EXT=".exe"
fi

LIST_FILE="$RESULTS_DIR/test_list.txt"

if [ -n "$SINGLE_FILE" ]; then
    printf "%s\n" "$SINGLE_FILE" > "$LIST_FILE"
else
    if [ -n "$CATEGORY" ]; then
        find "./tests/compile_tests/$CATEGORY" -name "$TESTS_TO_RUN" -print > "$LIST_FILE"
    else
        find "./tests/compile_tests" -name "$TESTS_TO_RUN" -print > "$LIST_FILE"
    fi
fi

PREPARED_CATEGORIES=","

# Each .bas file represents a separate test.
while IFS= read -r test
do
    [ -n "$test" ] || continue

    category=$(basename "$(dirname "$test")")
    testName=$(basename "$test" .bas)

    TESTCASE="$category/$testName"

    case "$PREPARED_CATEGORIES" in
        *,"$category",*)
            ;;
        *)
            prep="$ROOT_DIR/tests/compile_tests/$category/prepare.sh"
            if [ -f "$prep" ]; then
                prepareLog="$RESULTS_DIR/$category-prepare.txt"
                (cd "$ROOT_DIR/tests/compile_tests/$category" && sh "./prepare.sh") >"$prepareLog" 2>&1
                PREPERR=$?
                (exit $PREPERR)
                assert_success_named "prepare" "Prepare step failed:" cat "$prepareLog"
            fi
            PREPARED_CATEGORIES="$PREPARED_CATEGORIES$category,"
            ;;
    esac

    exeDir="$EXES_DIR/$category"
    mkdir -p "$exeDir"

    EXE="$exeDir/$testName-output$EXE_EXT"

    # If a .err file exists, then this test is actually testing a compilation error.
    testType="success"
    if [ -f "./tests/compile_tests/$category/$testName.err" ]; then
        testType="error"
    fi

    # Clean up existing EXE, so we don't use it by accident.
    rm -f "$EXE" "$EXE.license.txt" 2>/dev/null

    compileResultOutput="$RESULTS_DIR/$category-$testName-compile.txt"

    # Preserve any .flags file for later manual inspection (qbc does not support QB64-PE flags).
    if [ -f "./tests/compile_tests/$category/$testName.flags" ]; then
        cp "./tests/compile_tests/$category/$testName.flags" "$RESULTS_DIR/$category-$testName.flags.txt"
    fi

    # If the "compile-from-base" file exists, then this test should be compiled
    # from the repo root instead of the test directory.
    compileFromBase=""
    if [ -f "./tests/compile_tests/$category/$testName.compile-from-base" ]; then
        compileFromBase="y"
    fi

    EXE_ABS="$ROOT_DIR/$EXE"
    compileResultOutputAbs="$ROOT_DIR/$compileResultOutput"

    if [ "$compileFromBase" = "y" ]; then
        "$QBC_CMD" -o "$EXE_ABS" "$ROOT_DIR/tests/compile_tests/$category/$testName.bas" >"$compileResultOutputAbs" 2>&1
        ERR=$?
    else
        (cd "$ROOT_DIR/tests/compile_tests/$category" && \
            "$QBC_CMD" -o "$EXE_ABS" "$testName.bas" >"$compileResultOutputAbs" 2>&1)
        ERR=$?
    fi

    if [ "$testType" = "success" ]; then
        (exit $ERR)
        assert_success_named "Compile" "Compilation Error:" show_failure "$category" "$testName"

        [ -f "$EXE" ]
        assert_success_named "exe exists" "Executable was not created:" show_failure "$category" "$testName"

        # Some tests do not have an output file because they should compile successfully
        # but cannot be run everywhere.
        if [ ! -f "./tests/compile_tests/$category/$testName.output" ]; then
            continue
        fi

        expectedOutput="$ROOT_DIR/tests/compile_tests/$category/$testName.output"
        actualOutput="$RESULTS_DIR/$category-$testName-actual.output"
        diffOutput="$RESULTS_DIR/$category-$testName-diff.txt"

        actualOutputAbs="$ROOT_DIR/$actualOutput"

        (cd "$ROOT_DIR/tests/compile_tests/$category" && \
            "$EXE_ABS" "$ROOT_DIR/$RESULTS_DIR" "$TESTCASE" >"$actualOutputAbs" 2>&1)
        RUNERR=$?

        (exit $RUNERR)
        assert_success_named "run" "Execution Error:" cat "$actualOutput"

        diff -u "$expectedOutput" "$actualOutput" >"$diffOutput" 2>&1
        DIFFERR=$?

        (exit $DIFFERR)
        assert_success_named "result" "Result mismatch:" show_diff "$category" "$testName"
    else
        ! (exit $ERR)
        assert_success_named "Compile" "Compilation succeeded, expected an error:" show_failure "$category" "$testName"

        [ ! -f "$EXE" ]
        assert_success_named "exe absent" "Executable exists, it should not:" ls -l "$EXE" 2>/dev/null
    fi
done < "$LIST_FILE"
