#!/bin/bash

result=0

./tests/assert.sh ./tests/compile_tests.sh ./qbx64 || result=1
./tests/assert.sh ./tests/qbasic_tests.sh ./qbx64 || result=1
./tests/assert.sh ./tests/format_tests.sh ./qbx64 || result=1
./tests/assert.sh ./tests/add_prefix_test.sh ./qbx64 || result=1

exit $result
