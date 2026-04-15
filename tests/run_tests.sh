#!/bin/bash

result=0

compiler="./qbc"
if [ ! -x "$compiler" ] && [ -x "./qbc.exe" ]; then
	compiler="./qbc.exe"
fi

./tests/assert.sh ./tests/compile_tests.sh "$compiler" || result=1
./tests/assert.sh ./tests/qbasic_tests.sh "$compiler" || result=1
./tests/formatter_tests.sh "$compiler" || result=1

exit $result
