#!/bin/bash

result=0

category=""
testname=""
if [ "$#" -ge 1 ]; then
    category="$1"
fi
if [ "$#" -ge 2 ]; then
    testname="$2"
fi

compiler="./qbc"
if [ ! -x "$compiler" ] && [ -x "./qbc.exe" ]; then
	compiler="./qbc.exe"
fi

compile_args=("$compiler")
if [ -n "$category" ]; then
    compile_args+=("$category")
fi
if [ -n "$testname" ]; then
    compile_args+=("$testname")
fi

./tests/assert.sh ./tests/compile_tests.sh "${compile_args[@]}" || result=1
./tests/assert.sh ./tests/qbasic_tests.sh "$compiler" || result=1
./tests/formatter_tests.sh "$compiler" || result=1

exit $result
