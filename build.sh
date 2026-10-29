#!/bin/bash

## -------------------------------------
## setup submodules
## -------------------------------------
if [ ! -d "lib/raylib/src" ]; then
    git submodule update --init --recursive
fi

## -------------------------------------
## build raylib
## -------------------------------------
if [ ! -f "lib/raylib/src/libraylib.a" ]; then
	pushd lib/raylib/src
	make clean
	make PLATFORM=PLATFORM_DESKTOP RAYLIB_BUILD_MODE=DEBUG
	popd
fi

# ## -------------------------------------
# ## our build
# ## -------------------------------------
mkdir -p data

gcc $(realpath ./src/main.c) \
    -DBUILD_INTERNAL \
    -DENABLE_HACKY \
    -I./lib/raylib/src \
    ./lib/raylib/src/libraylib.a \
    -lGL -lm -lpthread -ldl -lrt -lX11 \
    -g \
    -Wall -o ./data/app
