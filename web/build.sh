#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The web player: web/player.html + the engine as WebAssembly -> web/index.html, one file. Needs clang and wasm-ld.
set -e
cd "$(dirname "$0")"
clang --target=wasm32 -O3 -ffreestanding -nostdlib -DSNAIL_WEB -DLOOK_HALF=240u -I../base/include \
    -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o player.wasm player.c ../app/dsp/snail.c ../app/dsp/trip.c ../app/dsp/look.c
python3 - <<'PY'
import base64
h = open("player.html").read()
open("index.html", "w").write(h.replace("@@WASM@@", base64.b64encode(open("player.wasm", "rb").read()).decode()))
PY
rm player.wasm
