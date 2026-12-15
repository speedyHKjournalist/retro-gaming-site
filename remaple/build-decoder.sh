#!/bin/sh
set -eu
cd "$(dirname "$0")"
src=${V64_DIR:-../../v86}/lib/zstd
mkdir -p client
cp "$src/LICENSE" client/ZSTD-LICENSE
"${EMCC:-../../emsdk/upstream/emscripten/emcc}" "$src/zstd.c" -Oz --no-entry -sEXPORTED_FUNCTIONS=_ZSTD_decompress,_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8 -sINITIAL_MEMORY=25165824 -sENVIRONMENT=worker -sMODULARIZE -sEXPORT_ES6 -o client/zstd.mjs
