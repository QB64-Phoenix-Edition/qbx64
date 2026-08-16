#!/bin/bash
# Arg 1: qb64 location
# Arg 2: Optional category to test

PREFIX="compilation"

ROOT_DIR=$(cd "$(dirname "$0")/.." && pwd)

RESULTS_DIR="$ROOT_DIR/tests/results/$PREFIX"

mkdir -p "$RESULTS_DIR"

QB64=$1

case "$QB64" in
    /*) QB64_PATH="$QB64" ;;
    *) QB64_PATH="$ROOT_DIR/$QB64" ;;
esac

if ! command -v cp_if_exists >/dev/null 2>&1; then
    cp_if_exists ()
    (
        [ -f "$1" ] && cp "$1" "$2"
    )
fi

# Provide the pass/fail helper if this script is run directly instead of being
# sourced by the assert.sh wrapper.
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

if [ "$#" -ge 2 ]; then
    CATEGORY="/$2"
fi

if [ "$#" -eq 3 ]; then
    TESTS_TO_RUN="$3"
else
    TESTS_TO_RUN='*.bas'
fi

show_failure()
{
    cat "$RESULTS_DIR/$1-$2-compile_result.txt"

    if [ -f "$RESULTS_DIR/$1-$2-compilelog.txt" ]; then
        cat "$RESULTS_DIR/$1-$2-compilelog.txt"
    else
        echo "(no compilelog produced by compiler)"
    fi
}

show_incorrect_result()
{
    printf "EXPECTED: '%s'\n" "$1"
    printf "GOT:      '%s'\n" "$2"
}

# This env variable exists when running in CI. It can also be defined locally
# to enable the small OS-dependent testing
#
# This is either win, lnx, or osx
OS=$CI_OS

# On Linux, we make use of xvfb-run to provide each test with a framebuffer
# based X server, which allows graphics to work.
if [ "$OS" == "lnx" ]; then
    LNX_PREFIX=xvfb-run
fi

# Each .bas file represents a separate test.
while IFS= read -r test
do 
    category=$(basename "$(dirname "$test")")
    testName=$(basename "$test" .bas)

    TESTCASE="$category/$testName"
    EXE="$RESULTS_DIR/$category-$testName - output"

    if [ "$OS" == "win" ]; then
        EXE="$EXE.exe"
    fi

    # If a .err file exists, then this test is actually testing a compilation error
    testType="success"
    if test -f "$ROOT_DIR/tests/compile_tests/$category/$testName.err"; then
        testType="error"
    fi

    # Clean up existing EXE, so we don't use it by accident
    rm -f "$EXE"*

    compileResultOutput="$RESULTS_DIR/$category-$testName-compile_result.txt"

    # A .flags file contains any extra compiler flags to provide to QB64 for this test
    compilerFlags=
    if test -f "$ROOT_DIR/tests/compile_tests/$category/$testName.flags"; then
        compilerFlags=$(cat "$ROOT_DIR/tests/compile_tests/$category/$testName.flags")
    fi

    # If the "compile-from-base" file exists, then this test should be compiled
    # from the ./qb64pe directory instead of the test directory
    compileFromBase=
    if test -f "$ROOT_DIR/tests/compile_tests/$category/$testName.compile-from-base"; then
        compileFromBase=y
    fi

    if [ "$compileFromBase" == "y" ]; then
        # -m and -q make sure that we get predictable results
        "$QB64_PATH" "-f:OptimizeCppProgram=true" "-f:StripDebugSymbols=false" $compilerFlags -q -m -x -z1 "$ROOT_DIR/tests/compile_tests/$category/$testName.bas" -o "$EXE" >"$compileResultOutput" 2>&1
        ERR=$?
    else
        pushd . >/dev/null
        cd "$ROOT_DIR/tests/compile_tests/$category"

        # -m and -q make sure that we get predictable results
        "$QB64_PATH" "-f:OptimizeCppProgram=true" "-f:StripDebugSymbols=false" $compilerFlags -q -m -x -z1 "$testName.bas" -o "$EXE" >"$compileResultOutput" 2>&1
        ERR=$?

        popd >/dev/null
    fi

    if [ "$testType" == "success" ]; then
        (exit $ERR)
        assert_success_named "Compile" "Compilation Error:" show_failure "$category" "$testName"

        test -f "$EXE"
        assert_success_named "exe exists" "$test-output executable does not exist!" show_failure "$category" "$testName"

        # Some tests do not have an output or err file because they should
        # compile successfully but cannot be run on the build agents
        if [ ! -f "$ROOT_DIR/tests/compile_tests/$category/$testName.output" ]; then
            continue
        fi

        expectedResult="$(cat "$ROOT_DIR/tests/compile_tests/$category/$testName.output")"

        pushd . > /dev/null
        cd "$ROOT_DIR/tests/compile_tests/$category"
        testResult=$(\
            QB64PE_LOG_HANDLERS=file \
            QB64PE_LOG_SCOPES="qb64,libqb,libqb-image,libqb-audio" \
            QB64PE_LOG_FILE_PATH="$RESULTS_DIR/$category-$testName-log.txt" \
            $LNX_PREFIX "$EXE" "$RESULTS_DIR" "$category-$testName" 2>&1)
        ERR=$?
        popd > /dev/null

        cat >"$RESULTS_DIR/$category-$testName-run-output.txt" <<<"$testResult"

        (exit $ERR)
        assert_success_named "run" "Execution Error:" echo "$testResult"

        [ "$testResult" == "$expectedResult" ]
        assert_success_named "result" "Result is wrong:" show_incorrect_result "$expectedResult" "$testResult"

        # Restart pulseaudio between each test to make sound tests work on Linux
        if [ "$CI_TESTING" == "y" ] && command -v pulseaudio > /dev/null
        then
            pulseaudio -k
            sleep .5
            pulseaudio -D
        fi
    else
        ! (exit $ERR)
        assert_success_named "Compile" "Compilation Success, was expecting error:" show_failure "$category" "$testName"

        ! test -f "$EXE"
        assert_success_named "Exe exists" "'$category-$testName - output' exists, it should not!" show_failure "$category" "$testName"

        expectedErr="$(cat "$ROOT_DIR/tests/compile_tests/$category/$testName.err")"

        diffResult=$(diff -y "$ROOT_DIR/tests/compile_tests/$category/$testName.err" "$compileResultOutput")
        assert_success_named "Error result" "Error reporting is wrong:" echo "$diffResult"
    fi
    done < <(find "$ROOT_DIR/tests/compile_tests$CATEGORY" -name "$TESTS_TO_RUN" -print)

# Return the accumulated result when this script is executed directly.
if [ "${0##*/}" = "compile_tests.sh" ]; then
    exit $TOTAL_RESULT
fi
