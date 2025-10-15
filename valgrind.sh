#!/bin/bash

if command -v valgrind &> /dev/null
then
    binary=$1
    shift 
    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --verbose --log-file=$binary-valgrind.txt ./$binary $@
else
    echo "Valgrind doesn't installed. Please install valgrind!"
    exit 0
fi
