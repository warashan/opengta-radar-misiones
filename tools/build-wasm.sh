#!/usr/bin/env bash
# Build the redistributable Wasm module, not the GTA data or the gasm runner.
set -euo pipefail
cd "$(dirname "$0")/.."
sdk=${WASI_SDK_PREFIX:-"$PWD/.deps/wasi-sdk"}
gasm=${GASM_C_SDK:-"$PWD/.deps/gasm-c-sdk"}
cc="$sdk/bin/clang"
if [[ ! -x "$cc" || ! -f "$gasm/include/gasm.h" ]]; then
  printf '%s\n' 'Faltan las dependencias. Ejecuta tools/fetch-gasm-sdk.sh.' >&2
  exit 1
fi
mkdir -p build-gasm
sources=()
while IFS= read -r path; do sources+=("$path"); done < <(find src -type f -name '*.c' ! -name vfs_host.c | LC_ALL=C sort)
"$cc" -std=c11 -O2 -DNDEBUG -DOPENGTA_QUICKSTATE -Isrc -I"$gasm/include" \
  -mexec-model=reactor -Wl,--stack-first -Wl,-z,stack-size=1048576 -Wl,--strip-debug \
  "${sources[@]}" -lm -o build-gasm/opengta.wasm
printf '%s\n' 'Generado: build-gasm/opengta.wasm'
