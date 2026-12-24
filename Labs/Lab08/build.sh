#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
compiler="${CXX:-g++}"
flags=(-std=c++11 -Wall -Wextra -pedantic -g)

cd exercise1
"$compiler" "${flags[@]}" -c swap.cpp -o swap.o
ar rcs libswap.a swap.o
"$compiler" "${flags[@]}" main.cpp -L. -lswap -o main

cd ../exercise2
"$compiler" "${flags[@]}" -fPIC -c match.cpp -o match.o
"$compiler" -shared match.o -o libmatch.so
"$compiler" "${flags[@]}" main.cpp -L. -lmatch -o main

cd ../exercise3
"$compiler" "${flags[@]}" main.cpp sales.cpp -o main

printf 'Built all three Lab08 exercises.\n'
