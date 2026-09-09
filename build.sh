#!/bin/bash

pushd tools
python ./metadesk.py ../src
popd

## -------------------------------------
## setup entrypoint folder if not exists
mkdir -p data
pushd data

# compile app
gcc $(realpath ../src/app/main.c) \
	-g \
	-Wall \
	-DBUILD_INTERNAL \
	-Wno-initializer-overrides \
	-Wno-unused-function \
	-Wno-missing-braces \
	-lX11 \
	-lm \
	-o app

popd

