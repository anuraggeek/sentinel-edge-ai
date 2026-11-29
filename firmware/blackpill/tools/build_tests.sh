#!/bin/bash
# Builds all test functions (used by "make tests" and by CI)
set -e
TEST_FUNCTIONS=$(grep -o -E '^void test_[a-z0-9_]+' Src/test/test.c | sed 's/^void //')
for test_function in $TEST_FUNCTIONS
do
    make HW=BLACKPILL TEST="$test_function"
done
