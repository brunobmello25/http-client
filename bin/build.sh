#!/bin/bash

mkdir -p data

BUILD_PLATFORM=false
if [[ "$*" == *"--build-platform"* ]]; then
	BUILD_PLATFORM=true
fi

mkdir -p target
pushd target

odin build ../src/app -out=./app.so.tmp -build-mode:shared -debug -error-pos-style:unix && mv app.so.tmp app.so
mv app.so ../data/app.so

if [ "$BUILD_PLATFORM" = "true" ]; then
	odin build ../src -out=./httpclient_linux -debug -error-pos-style:unix
	mv httpclient_linux ../data/httpclient_linux
fi

popd
