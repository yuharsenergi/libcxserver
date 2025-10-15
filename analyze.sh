#!/bin/bash


echo "clang-tidy check"
time clang-tidy src/libcxserver.cpp -checks=* -- -Iinclude > clang-report.txt

# exit 0

echo "cppcheck check"
CPP_REPORT="cppcheck-report.txt"
CPP_CHECKER_REPORT="cppcheck-checker-report.txt"
time cppcheck --enable=all --inconclusive --library=posix src/libcxserver.cpp example/*.cpp \
    -I include/ \
    --check-level=exhaustive \
    --output-file=${CPP_REPORT} \
    --output-format=text \
    --checkers-report=${CPP_CHECKER_REPORT}