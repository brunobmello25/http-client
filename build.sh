#!/bin/bash

# Timing setup
declare -A timings
start_time=$(date +%s.%N)

[[ " $* " == *" --build-platform "* ]] && BUILD_PLATFORM=true || BUILD_PLATFORM=false

time_step() {
    local step_name=$1
    local end_time=$(date +%s.%N)
    local duration=$(echo "$end_time - $start_time" | bc)
    timings["$step_name"]=$duration
    start_time=$end_time
}

print_report() {
    echo ""
    echo "========================================"
    echo "         BUILD TIME REPORT"
    echo "========================================"
    printf "%-30s %10s\n" "Step" "Time (s)"
    printf "%-30s %10s\n" "----" "--------"
    local total=0
    for step in "Submodules" "SDL" "SDL_ttf" "SDL_image" "App Compile"; do
        if [[ -n "${timings[$step]}" ]]; then
            printf "%-30s %10.2f\n" "$step" "${timings[$step]}"
            total=$(echo "$total + ${timings[$step]}" | bc)
        fi
    done
    printf "%-30s %10s\n" "----" "--------"
    printf "%-30s %10.2f\n" "TOTAL" "$total"
    echo "========================================"
}

## -------------------------------------
## setup submodules
## -------------------------------------
if [ ! -d "lib/sdl/src" ]; then
    git submodule update --init --recursive
fi
time_step "Submodules"

ROOT_DIR=$(pwd)

## -------------------------------------
## build sdl
## -------------------------------------
if [ ! -f "lib/sdl/build/libSDL3.a" ]; then
	pushd lib/sdl
	mkdir -p build
	cmake -S . -B build -DSDL_SHARED=OFF -DSDL_STATIC=ON
	cmake --build build
	popd
fi
time_step "SDL"

## -------------------------------------
## build sdl ttf
## -------------------------------------
if [ ! -f "./lib/sdl_ttf/build/libSDL3_ttf.a" ]; then
	pushd ./lib/sdl_ttf
	mkdir -p build
	cmake -S . -B build -DSDL3_DIR="${ROOT_DIR}/lib/sdl/build" -DSDLTTF_VENDORED=ON -DSDLTTF_HARFBUZZ=OFF -DBUILD_SHARED_LIBS=OFF
	cmake --build build
	popd
fi
time_step "SDL_ttf"

## -------------------------------------
## build sdl image
## -------------------------------------
if [ ! -f "./lib/sdl_image/build/libSDL3_image.a" ]; then
	pushd ./lib/sdl_image
	mkdir -p build
	cmake -S . -B build -DSDL3_DIR="${ROOT_DIR}/lib/sdl/build" -DBUILD_SHARED_LIBS=OFF
	cmake --build build
	popd
fi
time_step "SDL_image"

# ## -------------------------------------
# ## our build
# ## -------------------------------------
mkdir -p data

gcc $(realpath ./src/app/app.c) \
    -I./lib/clay \
    -DBUILD_INTERNAL \
    -DENABLE_HACKY \
    -g \
    -Wall -fPIC -shared -o ./data/app_tmp.so
mv -f ./data/app_tmp.so ./data/app.so
time_step "App Compile"

if $BUILD_PLATFORM; then
    # compile app
    gcc $(realpath ./src/main.c) \
	    -g \
	    -Wall \
	    -DBUILD_INTERNAL \
	    -DHOT_RELOAD \
	    -DENABLE_HACKY \
	    -Wno-unused-function \
	    -Wno-missing-braces \
	    -I./lib/clay \
	    -I./lib/stb \
	    -I./lib/sdl/include ./lib/sdl/build/libSDL3.a \
	    -I./lib/sdl_ttf/include ./lib/sdl_ttf/build/libSDL3_ttf.a \
	    ./lib/sdl_ttf/build/external/freetype-build/libfreetype.a \
	    -I./lib/sdl_image/include ./lib/sdl_image/build/libSDL3_image.a \
	    -rdynamic -lm -ldl \
	    -o data/app
    time_step "Platform Compile"
fi

# print_report
