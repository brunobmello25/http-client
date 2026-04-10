#!/bin/bash

mkdir -p target
pushd target

odin build ../src -out=./httpclient -debug -error-pos-style:unix

popd
