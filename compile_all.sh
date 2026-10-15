#!/usr/bin/env bash

gcc -lpthread server.cpp -o server.run
gcc client.cpp -o client.run
echo Compiled all.