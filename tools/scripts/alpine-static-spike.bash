#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Tries a fully static build of the game inside the Alpine static
# tools container, runs the unit tests against the static binaries,
# proves the game binary is static, and leaves a ready-to-run tree
# for trying on other distributions.
#
# Nothing in the repository is touched. The source is copied into the
# container and built there.
#
# $1 - container tech        podman | docker
# $2 - image                 ghcr.io/.../alpine-static-tools:3.21
# $3 - repo directory        absolute path
# $4 - output directory      absolute path, e.g. <repo>/_build/alpine-static
#
# Result:
#     <output>/bin/royalcraps
#     <output>/share/royalcraps/...     the assets, as an install would
#
# -----------------------------------------------------------------

set -euo pipefail

CNTR_TECH=$1
IMAGE=$2
REPO=$3
OUT=$4

[ -d "$REPO/src" ] || { echo "Not a repository folder: $REPO"; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT"

$CNTR_TECH run --rm \
    --volume "$REPO":/src:ro \
    --volume "$OUT":/out \
    "$IMAGE" bash -euo pipefail -c '

    echo "== Copying source"
    mkdir -p /work/royalcraps
    tar -C /src --exclude=./_build --exclude=./.git -cf - . \
        | tar -C /work/royalcraps -xf -
    cd /work/royalcraps

    echo "== Conan install (libraries come from the image cache)"
    conan install tools/conan/conanfile.py \
        --lockfile=tools/conan/prod.lock \
        --settings=build_type=Release \
        --build=missing

    echo "== CMake configure, static link"
    cmake src -B _build/prod \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE=generators/conan_toolchain.cmake \
        -DCMAKE_EXE_LINKER_FLAGS=-static \
        -DCMAKE_CXX_FLAGS=-DNCURSES_WIDECHAR=1

    echo "== Build"
    make -C _build/prod -j"$(nproc)"

    echo "== Unit tests, linked statically against musl"
    ctest --test-dir _build/prod --output-on-failure

    BIN=$(find _build/prod -type f -name royalcraps -perm -u+x | head -1)
    [ -n "$BIN" ] || { echo "No royalcraps binary found"; exit 1; }

    echo "== Is it static?"
    file "$BIN"
    if ! file "$BIN" | grep -q "statically linked"; then
        echo "FAIL: $BIN is not statically linked"
        exit 1
    fi

    echo "== Version"
    "$BIN" --version

    echo "== Staging into /out"
    mkdir -p /out/bin /out/share/royalcraps
    cp "$BIN" /out/bin/royalcraps
    cp -r assets/. /out/share/royalcraps/
    ls -l /out/bin/royalcraps
'

echo
echo "Static binary tree is in: $OUT"
echo "Try it on another distribution, for example:"
echo "  make cntr-try-alpine-static"
echo "  $CNTR_TECH run --rm -it -e TERM=\$TERM --volume $OUT:/rc:ro debian:12-slim /rc/bin/royalcraps"
