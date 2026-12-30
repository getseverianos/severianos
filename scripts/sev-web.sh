#!/usr/bin/env bash
# sev-web.sh — builds site/sev.wasm, the Sev on the website, from the code
# sevlive draws with. Run it after changing scenes.h or atlas.h and commit the
# result. Needs clang and lld.
set -euo pipefail
cd "$(dirname "$0")/.."

inc=$(mktemp -d)
trap 'rm -f "$inc"/*.h; rmdir "$inc"' EXIT
touch "$inc"/{math,stdlib,string}.h        # sev.c brings its own

clang --target=wasm32 -std=c11 -O2 -ffast-math -mbulk-memory -mnontrapping-fptoint \
    -ffreestanding -nostdlib -Wall -Wextra -Wno-unused-function \
    -I "$inc" -I packages/severian-live/source \
    -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 \
    -o site/sev.wasm site/sev.c
printf 'site/sev.wasm: %s bytes\n' "$(stat -c %s site/sev.wasm)"
