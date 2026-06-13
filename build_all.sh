#!/bin/bash

echo "Compiling project versions matching the CaesarEngine class structure..."

g++ -std=c++17 -O3 -I./include src/v1_baseline.cpp -o v1_baseline

g++ -std=c++17 -O3 -I./include src/v2_multithreaded.cpp -o v2_multithreaded

g++ -std=c++17 -O3 -I./include src/v3_mmap.cpp -o v3_mmap

g++ -std=c++17 -O3 -mavx2 -I./include src/v4_final.cpp -o v4_final

echo "Compilation finalized successfully."