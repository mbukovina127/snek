#!/usr/bin/env bash

gcc -Wall -Wextra -o play game.c -lpthread;
gcc -Wall -Wextra -o launch launcher.c -xterm;
./launch
# ./play
