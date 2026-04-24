#!/bin/bash

mkdir -p data
mkdir -p target
mkdir -p lib/clay-odin/linux

# IF --build-clay: compile clay
if [[ "$*" == *"--build-clay"* ]]; then
    gcc -c -DCLAY_IMPLEMENTATION -fPIC -g -O0 -o lib/clay-odin/linux/clay.o lib/clay-odin/clay.c
    ar rcs lib/clay-odin/linux/clay.a lib/clay-odin/linux/clay.o
    ranlib lib/clay-odin/linux/clay.a
fi

# Build app (always runs)
pushd target
odin build ../src/app -out=./app.so.tmp -build-mode:shared -debug -error-pos-style:unix && mv app.so.tmp app.so
mv app.so ../data/app.so
popd

# IF --build-platform: build platform
if [[ "$*" == *"--build-platform"* ]]; then
    pushd target
    odin build ../src -out=./httpclient_linux -debug -error-pos-style:unix
    mv httpclient_linux ../data/httpclient_linux
    popd
fi
