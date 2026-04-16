#!/bin/bash

# Check for --build-platform flag anywhere in arguments
BUILD_PLATFORM=false
if [[ "$*" == *"--build-platform"* ]] || [ "${BUILD_PLATFORM:-false}" = "true" ]; then
	BUILD_PLATFORM=true
fi

echo $BUILD_PLATFORM

mkdir -p target
pushd target

odin build ../src/app -out=./app.so -build-mode:shared -debug -error-pos-style:unix

if [ "$BUILD_PLATFORM" = "true" ]; then
	odin build ../src -out=./httpclient_linux -debug -error-pos-style:unix
fi

popd
