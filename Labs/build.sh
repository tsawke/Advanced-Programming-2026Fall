#!/usr/bin/env bash
set -e
cd -- "$(dirname -- "$0")"
for lab in Lab04 Lab05 Lab06; do
    mkdir -p "$lab/bin"
    for source in "$lab"/*.cpp; do
        "${CXX:-g++}" -std=c++11 -g "$source" -o "$lab/bin/$(basename "$source" .cpp)"
    done
done
