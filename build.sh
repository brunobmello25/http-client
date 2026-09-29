#!/bin/bash

## -------------------------------------
## setup submodules
## -------------------------------------
git submodule update --init

# ## -------------------------------------
# ## build glfw
# ## -------------------------------------
# if [ ! -f "lib/glfw/build/src/libglfw3.a" ]; then
# 	pushd lib/glfw
# 	mkdir -p build
# 	cmake -S . -B ./build
# 	pushd ./build
# 	make
# 	popd
# 	popd
# fi

## -------------------------------------
## build sdl
## -------------------------------------
if [ ! -f "lib/sdl/build/libSDL3.so" ]; then
	pushd lib/sdl
	mkdir build
	cmake -S . -B build
	cmake --build build
	popd
fi

## -------------------------------------
## build sdl ttf
## -------------------------------------
if [ ! -f "./lib/sdl_ttf/build/libSDL3_ttf.so" ]; then
	pushd ./lib/sdl_ttf
	mkdir build
	cmake -S . -B build
	cmake --build build
	popd
fi

## -------------------------------------
## build sdl image
## -------------------------------------
if [ ! -f "./lib/sdl_image/build/libSDL3_image.so" ]; then
	pushd ./lib/sdl_image
	mkdir build
	cmake -S . -B build
	cmake --build build
	popd
fi

## -------------------------------------
## our build
## -------------------------------------
mkdir -p data

# compile app
gcc $(realpath ./src/httpclient.c) \
	-g \
	-Wall \
	-DBUILD_INTERNAL \
	-Wno-unused-function \
	-Wno-missing-braces \
	-I./lib/clay \
	-I./lib/sdl/include ./lib/sdl/build/libSDL3.so \
	-I./lib/sdl_ttf/include ./lib/sdl_ttf/build/libSDL3_ttf.so \
	-I./lib/sdl_image/include ./lib/sdl_image/build/libSDL3_image.so \
	-lm \
	-o data/app
