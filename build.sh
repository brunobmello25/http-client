#!/bin/bash

## -------------------------------------
## setup submodules
## -------------------------------------
git submodule update --init

## -------------------------------------
## build glfw
## -------------------------------------
if [ ! -f "lib/glfw/build/src/libglfw3.a" ]; then
	pushd lib/glfw
	mkdir -p build
	cmake -S . -B ./build
	pushd ./build
	make
	popd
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
	-Wno-initializer-overrides \
	-Wno-unused-function \
	-Wno-missing-braces \
	-I./lib/glfw/include ./lib/glfw/build/src/libglfw3.a \
	-I./lib/clay \
	-lOpenGL \
	-lm \
	-o data/app
