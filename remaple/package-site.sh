#!/bin/sh
# Run from the site root after prepare.py. Only include public runtime files.
set -eu
export COPYFILE_DISABLE=1
tar -czf "${1:?Specify an output .tar.gz outside the site}" \
    app.js game.html library.js index.html ReMaple.html v86-e1000.js \
    remaple/*.js remaple/style.css remaple/edge.wgsl \
    remaple/client/ZSTD-LICENSE remaple/client/build.json remaple/client/index.json \
    remaple/client/audio.js remaple/client/page.js remaple/client/v083-startup.js \
    remaple/client/worker.js remaple/client/gpu.mjs remaple/client/input.mjs \
    remaple/client/resources.mjs remaple/client/startup.mjs remaple/client/tiles.mjs \
    remaple/client/zstd.mjs remaple/client/zstd.wasm
