#!/usr/bin/env bash

g++ --std=c++20 -Wall -Wextra -pthread server.cpp -o server.run -lcrypto
g++ client.cpp -o client.run
echo Compiled all.