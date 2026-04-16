#!/bin/bash

BUILD_PLATFORM=${1:-false}

mkdir -p target
pushd target

odin build ../src -out=./app -debug -error-pos-style:unix

# if [ "$BUILD_PLATFORM" = "true" ]; then
# 	odin build ../src -out=./httpclient_linux -debug -error-pos-style:unix -platform:linux
# fi

popd
