#!/usr/bin/env bash
set -e
#g++ --std=c++20 -Wall -Wextra -pthread server.cpp -o server.run -lcrypto
#g++ client.cpp -o client.run

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
echo Compiled all.
