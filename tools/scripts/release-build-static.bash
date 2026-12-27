#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Builds the production binary fully statically in the Alpine static
# tools container, runs the unit tests against it, proves it is static,
# and leaves a ready-to-run tree. Nothing in the repository is touched:
# the source is copied into the container and built there.
#
# $1 - container tech        podman | docker
# $2 - image                 name:tag or name@digest
# $3 - repo directory        absolute path
# $4 - output directory      absolute path, e.g. <repo>/_build/release/static
#
# Environment:
#   RELEASE_BUILD=1   stamp the binary with the contents of the version
#                     file. Used only by the release pipeline, after the
#                     version has been bumped. Without it the binary
#                     carries the development version from git describe.
#
# Result:
#     <output>/bin/royalcraps
#     <output>/share/royalcraps/...     the assets
#     <output>/share/doc/royalcraps/... Readme, changelog, LICENSE
#   all placed by tools/cmake/install-rules.cmake.
#
# The container image holds the compiled Conan libraries, see
# tools/containers/spec-files/dockerfile-alpine-static-tools.
#
# -----------------------------------------------------------------

set -euo pipefail

CNTR_TECH=$1
IMAGE=$2
REPO=$3
OUT=$4
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

[ -d "$REPO/src" ] || { echo "Not a repository folder: $REPO"; exit 1; }

# Pull the image only if it is not already here.
if ! $CNTR_TECH image exists "$IMAGE" 2> /dev/null &&
   ! $CNTR_TECH image inspect "$IMAGE" > /dev/null 2>&1; then
    echo "== Pulling $IMAGE"
    $CNTR_TECH pull "$IMAGE"
fi

# Environment handed to the container: the git derived build info, and
# who is building.
ENVFILE=$(mktemp)
trap 'rm -f "$ENVFILE"' EXIT
"$SCRIPT_DIR/git-build-info.bash" "$REPO" > "$ENVFILE"
echo "LOGNAME=${LOGNAME:-${USER:-unknown}}" >> "$ENVFILE"
[ -n "${GITHUB_ACTOR:-}" ] && echo "GITHUB_ACTOR=$GITHUB_ACTOR" >> "$ENVFILE"
[ -n "${RELEASE_BUILD:-}" ] && echo "BLD_RELEASE_BUILD=1" >> "$ENVFILE"

rm -rf "$OUT"
mkdir -p "$OUT"

$CNTR_TECH run --rm \
    --env-file "$ENVFILE" \
    --volume "$REPO":/src:ro \
    --volume "$OUT":/out \
    "$IMAGE" bash -euo pipefail -c '

    echo "== Copying source"
    # Unpacked with BusyBox tar. GNU tar uses a system call (fchmodat2)
    # that the sandbox of older podman releases refuses.
    mkdir -p /work/royalcraps
    tar -C /src --exclude=./_build --exclude=./.git -cf - . \
        | busybox tar -C /work/royalcraps -xf -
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
        -DCMAKE_EXE_LINKER_FLAGS=-static

    echo "== Build"
    make -C _build/prod -j"$(nproc)"

    echo "== Unit tests, linked statically against musl"
    ctest --test-dir _build/prod --output-on-failure

    BIN=_build/prod/bin/royalcraps
    [ -x "$BIN" ] || { echo "No royalcraps binary found"; exit 1; }

    echo "== Is it static?"
    file "$BIN"
    if ! file "$BIN" | grep -Eq "statically linked|static-pie linked"; then
        echo "FAIL: $BIN is not statically linked"
        exit 1
    fi
    if readelf -lW "$BIN" | grep -q INTERP ||
       readelf -dW "$BIN" 2> /dev/null | grep -q NEEDED; then
        echo "FAIL: $BIN needs a program interpreter or shared libraries"
        exit 1
    fi

    echo "== Version"
    "$BIN" --version

    echo "== Installing into /out (the same install rules a player gets)"
    cmake --install _build/prod --prefix /out --strip
    ls -l /out/bin/royalcraps
'

echo
echo "Static binary tree is in: $OUT"
