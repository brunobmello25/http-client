#!/bin/bash

# read compile flags from compile_flags.txt to be in sync with LSP
shared_flags=()
while IFS= read -r line; do
	[[ -z ${line// } || $line == \#* ]] && continue
	shared_flags+=("$line")
done < compile_flags.txt

## setup entrypoint folder if not exists
mkdir -p data
pushd data

# compile app
gcc $(realpath ../src/app/main.c) \
	"${shared_flags[@]}" \
	-lX11 \
	-lm \
	-o app

# generate tags at project root (editor auto-detect)
ctags -R -o ../tags ../src

popd

