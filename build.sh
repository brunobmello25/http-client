#!/bin/bash

# read compile flags from compile_flags.txt to be in sync with LSP
shared_flags=()
while IFS= read -r line; do
	[[ -z ${line// } || $line == \#* ]] && continue
	shared_flags+=("$line")
done < compile_flags.txt

# check if --build-platform was passed
[[ " $@ " =~ " --build-platform " ]] && BUILD_PLATFORM=true || BUILD_PLATFORM=false

## setup entrypoint folder if not exists
mkdir -p data
pushd data

gcc $(realpath ../src/app.c) \
	"${shared_flags[@]}" \
	-fPIC -shared \
	-o app.so.tmp
mv app.so.tmp app.so

# compile platform
if [ "$BUILD_PLATFORM" = true ]; then
	gcc $(realpath ../src/linux_main.c) \
		"${shared_flags[@]}" \
		-lX11 \
		-export-dynamic \
		-lm \
		-o app
fi

# generate tags at project root (editor auto-detect)
ctags -R -o ../tags ../src

popd

