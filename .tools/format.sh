#!/bin/sh

# Format all C files in the src directory
clang-format -i --style=file src/**/*.c src/**/*.h src/*.c
