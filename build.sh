#!/bin/bash

build_platform=false; [[ " $* " == *" --build-platform "* ]] && build_platform=true


## -------------------------------------
## setup submodules
## -------------------------------------
if [ ! -d "lib/raylib/src" ]; then
    git submodule update --init --recursive
fi

## -------------------------------------
## build raylib
## -------------------------------------
if [ ! -f "lib/raylib/src/libraylib.so" ]; then
	pushd lib/raylib/src
	make clean
	make PLATFORM=PLATFORM_DESKTOP RAYLIB_BUILD_MODE=DEBUG RAYLIB_LIBTYPE=SHARED
	popd
fi

# ## -------------------------------------
# ## our build
# ## -------------------------------------
mkdir -p data

# -fcf-protection fixes the issue we were having with steping into macros on the debugger
gcc $(realpath ./src/app/app.c) \
    -I./src \
    -g -fPIC -shared \
    -DENABLE_HACKY \
    -Wall -Werror -pedantic -std=c99 -Wno-missing-braces \
    -o ./data/app.so.tmp && mv ./data/app.so.tmp ./data/app.so

if [ "$build_platform" = true ]; then
    echo "build platform"
    gcc $(realpath ./src/platform/linux_raylib.c) \
	-DBUILD_INTERNAL \
	-DENABLE_HACKY \
	-DHOT_RELOAD \
	-D_GNU_SOURCE \
	-I./lib/raylib/src -I./src \
	-L./lib/raylib/src -lraylib \
	-Wl,-rpath,'$ORIGIN/../lib/raylib/src' \
	-rdynamic -g -Wall -Werror \
	-lGL -lm -lpthread -ldl -lrt -lX11 \
	-std=c99 -Wall -Werror -pedantic -Wno-missing-braces \
	-o ./data/app
fi
