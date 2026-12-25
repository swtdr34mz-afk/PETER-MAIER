#!/bin/sh
cd "$(dirname "$0")" && g++ -O3 -march=native -ffast-math -fno-finite-math-only -std=c++17 -shared -fPIC -Wall -Wno-misleading-indentation panflute_c.cpp -o /tmp/panflute.so
