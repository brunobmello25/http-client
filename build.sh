#!/bin/bash

# read compile flags from compile_flags.txt to be in sync with LSP
flags=()
while IFS= read -r line; do
	[[ -z ${line// } || $line == \#* ]] && continue
	flags+=("$line")
done < compile_flags.txt

## setup entrypoint folder if not exists
mkdir -p data

# compile platform
pushd data
gcc $(realpath ../src/linux_main.c) \
	"${flags[@]}" \
	-lX11 \
	-o app
popd

