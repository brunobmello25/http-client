#!/bin/bash

## -------------------------------------
## setup submodules
## -------------------------------------
git submodule update --init --recursive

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

# ## -------------------------------------
# ## our build
# ## -------------------------------------
mkdir -p data

# compile app
gcc $(realpath ./src/httpclient.c) \
	-g \
	-Wall \
	-DBUILD_INTERNAL \
	-Wno-unused-function \
	-Wno-missing-braces \
	-I./lib/clay \
	-I./lib/sdl/include ./lib/sdl/build/libSDL3.a \
	-I./lib/sdl_ttf/include ./lib/sdl_ttf/build/libSDL3_ttf.a \
	./lib/sdl_ttf/build/external/freetype-build/libfreetype.a \
	-I./lib/sdl_image/include ./lib/sdl_image/build/libSDL3_image.a \
	-lm \
	-o data/app
